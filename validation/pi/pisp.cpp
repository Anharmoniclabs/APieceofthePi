// Anharmonic Labs. V4L2 adapter for the Raspberry Pi 5 back end.
#include <algorithm>
#include <cerrno>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <exception>
#include <fcntl.h>
#include <fstream>
#include <linux/media/raspberrypi/pisp_be_config.h>
#include <linux/videodev2.h>
#include <poll.h>
#include <stdexcept>
#include <string>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <unistd.h>
#include <vector>
#ifdef __aarch64__
#include <arm_neon.h>
#endif
using namespace std;
using Clock = chrono::steady_clock;
constexpr int W = 128, H = 128, N = W * H;
void ck(bool b, const char *s) {
  if (!b)
    throw runtime_error(string(s) + ": " + strerror(errno));
}
void io(int f, unsigned long r, void *p) {
  int n;
  do {
    n = ioctl(f, r, p);
  } while (n < 0 && errno == EINTR);
  ck(n == 0, "ioctl");
}
struct Q {
  int fd = -1;
  v4l2_buf_type type;
  void *ptr = MAP_FAILED;
  size_t len = 0;
  unsigned stride = 0, used = 0;
  bool live = false;
  bool meta;
  Q(const char *path, v4l2_buf_type t, const char *name)
      : type(t), meta(t == V4L2_BUF_TYPE_META_OUTPUT) {
    fd = open(path, O_RDWR | O_NONBLOCK);
    ck(fd >= 0, path);
    v4l2_capability c{};
    io(fd, VIDIOC_QUERYCAP, &c);
    ck(
        string((char *)c.driver) == "pispbe" &&
            [&]() {
              string node = string(path);
              node = node.substr(node.find_last_of(47) + 1);
              ifstream f("/sys/class/video4linux/" + node + "/name");
              string actual;
              getline(f, actual);
              return actual == string("pispbe-") + name;
            }(),
        "wrong node");
    v4l2_format f{};
    f.type = t;
    if (meta) {
      f.fmt.meta.dataformat = v4l2_fourcc('R', 'P', 'B', 'C');
      f.fmt.meta.buffersize = sizeof(pisp_be_tiles_config);
    } else {
      f.fmt.pix_mp.width = W;
      f.fmt.pix_mp.height = H;
      f.fmt.pix_mp.pixelformat = v4l2_fourcc('R', 'G', 'B', '6');
      f.fmt.pix_mp.field = V4L2_FIELD_NONE;
      f.fmt.pix_mp.num_planes = 1;
      f.fmt.pix_mp.plane_fmt[0].bytesperline = W * 6;
    }
    io(fd, VIDIOC_S_FMT, &f);
    if (meta) {
      ck(f.fmt.meta.dataformat == v4l2_fourcc('R', 'P', 'B', 'C') &&
             f.fmt.meta.buffersize >= sizeof(pisp_be_tiles_config),
         "metadata ABI");
      used = sizeof(pisp_be_tiles_config);
    } else {
      auto &p = f.fmt.pix_mp;
      ck(p.width == W && p.height == H && p.num_planes == 1 &&
             p.pixelformat == v4l2_fourcc('R', 'G', 'B', '6'),
         "RGB48 negotiation");
      stride = p.plane_fmt[0].bytesperline;
      used = p.plane_fmt[0].sizeimage;
      ck(stride >= W * 6 && used >= stride * H, "stride");
    }
    v4l2_requestbuffers r{};
    r.count = 1;
    r.type = t;
    r.memory = V4L2_MEMORY_MMAP;
    io(fd, VIDIOC_REQBUFS, &r);
    ck(r.count >= 1, "buffers");
    v4l2_buffer b{};
    v4l2_plane p{};
    init(b, p);
    io(fd, VIDIOC_QUERYBUF, &b);
    len = meta ? b.length : p.length;
    ck(len >= used, "buffer size");
    ptr = mmap(nullptr, len, PROT_READ | PROT_WRITE, MAP_SHARED, fd,
               meta ? b.m.offset : p.m.mem_offset);
    ck(ptr != MAP_FAILED, "mmap");
  }
  void init(v4l2_buffer &b, v4l2_plane &p) {
    b.type = type;
    b.memory = V4L2_MEMORY_MMAP;
    if (!meta) {
      b.length = 1;
      b.m.planes = &p;
    }
  }
  void queue() {
    v4l2_buffer b{};
    v4l2_plane p{};
    init(b, p);
    if (meta)
      b.bytesused = used;
    else {
      p.length = len;
      p.bytesused = type == V4L2_BUF_TYPE_VIDEO_OUTPUT_MPLANE ? used : 0;
    }
    io(fd, VIDIOC_QBUF, &b);
  }
  void start() {
    io(fd, VIDIOC_STREAMON, &type);
    live = true;
  }
  void done() {
    pollfd pfd{
        fd,
        short(type == V4L2_BUF_TYPE_VIDEO_CAPTURE_MPLANE ? POLLIN : POLLOUT),
        0};
    int rc = poll(&pfd, 1, 3000);
    if (rc == 0)
      throw runtime_error("PiSP timeout after 3 seconds");
    ck(rc > 0, "poll");
    v4l2_buffer b{};
    v4l2_plane p{};
    init(b, p);
    io(fd, VIDIOC_DQBUF, &b);
    ck(!(b.flags & V4L2_BUF_FLAG_ERROR), "hardware buffer error");
    if (type == V4L2_BUF_TYPE_VIDEO_CAPTURE_MPLANE)
      ck(p.bytesused >= stride * H, "short capture");
  }
  ~Q() {
    if (live)
      ioctl(fd, VIDIOC_STREAMOFF, &type);
    if (ptr != MAP_FAILED)
      munmap(ptr, len);
    if (fd >= 0)
      close(fd);
  }
};

struct Engine {
  Q in{"/dev/video28", V4L2_BUF_TYPE_VIDEO_OUTPUT_MPLANE, "input"},
      out{"/dev/video31", V4L2_BUF_TYPE_VIDEO_CAPTURE_MPLANE, "output0"},
      cfg{"/dev/video35", V4L2_BUF_TYPE_META_OUTPUT, "config"};
  bool started = false;
  void run(const uint16_t *x, const int16_t *matrix, uint16_t *z) {
    pisp_be_tiles_config c{};
    auto &g = c.config;
    g.global.rgb_enables = PISP_BE_RGB_ENABLE_INPUT | PISP_BE_RGB_ENABLE_CCM |
                           PISP_BE_RGB_ENABLE_OUTPUT0;
    g.input_format = {W, H, PISP_IMAGE_FORMAT_THREE_16, (int)in.stride, 0};
    g.output_format[0].image = {W, H, PISP_IMAGE_FORMAT_THREE_16,
                                (int)out.stride, 0};
    g.output_format[0].hi = g.output_format[0].hi2 = 65535;
    for (int j = 0; j < 9; j++)
      g.ccm.coeffs[j] = matrix[j];
    c.num_tiles = 1;
    auto &t = c.tiles[0];
    t.edge = 15;
    t.input_width = t.output_width[0] = W;
    t.input_height = t.output_height[0] = H;
    t.resample_in_width[0] = W;
    t.resample_in_height[0] = H;
    for (int y = 0; y < H; y++)
      memcpy((char *)in.ptr + y * in.stride, x + y * W * 3, W * 6);
    memset(out.ptr, 0xa5, out.len);
    memcpy(cfg.ptr, &c, sizeof c);
    out.queue();
    in.queue();
    cfg.queue();
    if (!started) {
      out.start();
      in.start();
      cfg.start();
      started = true;
    }
    out.done();
    in.done();
    cfg.done();
    for (int y = 0; y < H; y++)
      for (int j = 0; j < W; j++) {
        int i = y * W + j;
        auto *p = (uint16_t *)((char *)out.ptr + y * out.stride) + 3 * j;
        for (int ch = 0; ch < 3; ch++)
          z[3 * i + ch] = p[ch];
      }
  }
};
extern "C" int forward_ccm(const uint16_t *x, const int16_t *matrix,
                           uint16_t *z, char *error, size_t size) {
  try {
    static Engine engine;
    engine.run(x, matrix, z);
    return 0;
  } catch (const std::exception &e) {
    snprintf(error, size, "%s", e.what());
    return -1;
  }
}
