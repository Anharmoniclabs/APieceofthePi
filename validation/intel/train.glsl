#version 450
layout(local_size_x=32) in;
layout(binding=0,rgb10_a2) writeonly uniform image2D nextFrame;
layout(binding=1) uniform sampler2D prior;
layout(std430,binding=0) readonly buffer Input {int sampleData[];};
layout(std430,binding=1) readonly buffer Control {uint colors[64];};
layout(std430,binding=2) writeonly buffer History {int hist[];};
layout(std430,binding=3) buffer Scratch {
 int w[7776]; // [lane,layer,coefficient]
 int a[27216]; // [lane,layer incl input,element]
 int err[23328];
 int routing[13824];
};
layout(location=0) uniform int stage;
layout(location=1) uniform int stepNo;
layout(location=2) uniform int consume;
const int lanes=144;
const int count=1296;
const int stride=96*(27+3*6*27);
int readSlot(int p){
 vec3 v=round(texelFetch(prior,ivec2(p%256,p/256),0).rgb*1023.);
 float r=(v.r-512.)/448.,b=(v.b-512.)/448.,g=((v.g-64.)/876.-.2126*r-.0722*b)/.7152;
 return int(r>.5)|(int(g>.5)<<1)|(int(b>.5)<<2);
}
void writeSlot(int p,int key){
 uint c=colors[key];
 uvec3 raw=uvec3((c>>20u)&1023u,(c>>10u)&1023u,c&1023u);
 imageStore(nextFrame,ivec2(p%256,p/256),vec4(vec3(raw.bgr)/1023.,1.));
}
int start(int j,int d){return (j/d)*3*d+j%d;}
int widthAt(int k){return k<2?1:(k<4?3:9);}
int bitSign(int mask,int i){return 2*((mask>>i)&1)-1;}
// Reduce a signed matrix to three fixed rows by sending an absent row to (+,-,-).
// An output selector holds two row bits and a sign bit per output.
void encode(int p,ivec3 x,int wi,bool transposeW,bool test,int code){
 int used=0, rows=0;
 for(int r=0;r<3;r++){
  int id=0;
  for(int c=0;c<3;c++){
   int z;
   if(test)z=bitSign(code,3*r+c);
   else z=w[wi+(transposeW?3*c+r:3*r+c)];
   id|=int(z<0)<<(2-c);
  }
  int norm=(id&4)!=0?(7^id):id;
  used|=1<<norm;
  rows|=(norm|(id&4))<<(3*r);
 }
 int flip=findLSB((~used)&15)^3;
 routing[p]=rows^(flip*73);
 int key=(x.x+1)*9 + (x.y*(1-(flip&2))+1)*3 + (x.z*(1-2*(flip&1))+1);
 writeSlot(p,key);
 if(transposeW||test)writeSlot(p+(test?13824:count),key+27);
}
ivec3 decode(int p,bool backwards,bool test){
 int pos=readSlot(p);
 int neg=backwards?readSlot(p+(test?13824:count)):(pos^7);
 ivec3 v;
 for(int r=0;r<3;r++){
  int id=(routing[p]>>(3*r))&7;
  int col=id&3;
  v[r]=(((pos>>col)&1)-((neg>>col)&1))*((id&4)!=0?-1:1);
 }
 return v;
}
void main(){
 int p=int(gl_GlobalInvocationID.x);
 if(stage==12){
  if(p>=13824)return;
  int code=p/27,t=p%27;
  if(consume==0)encode(p,ivec3(t/9-1,(t/3)%3-1,t%3-1),0,false,true,code);
  else{
   ivec3 v=decode(p,true,true);
   for(int r=0;r<3;r++)hist[96*lanes*111+3*p+r]=v[r];
  }
  return;
 }
 if(p>=count)return;
 int lane=p/9,j=p%9,job=lane/9,arm=(lane%9)/3;
 int ib=job*stride+stepNo*513;
 int ob=(stepNo*lanes+lane)*111;
 bool back=stage>=6;
 int k=back?11-stage:stage;
 int d=widthAt(k),b=start(j,d);
 int wi=(lane*6+k)*9,ai=(lane*7+k)*27,ei=(lane*6+k)*27;
 if(consume==0){
  if(back&&arm==2)return;
  ivec3 x;
  for(int c=0;c<3;c++){
   int off=b+c*d;
   if(back)x[c]=err[ei+off];
   else if(k==0){
    x[c]=sampleData[ib+off];
    a[ai+off]=x[c];
   }else x[c]=a[ai+off];
  }
  encode(p,x,wi,back,false,0);
  return;
 }
 if(!back){
  ivec3 y=decode(p,false,false);
  int loss=0;
  for(int r=0;r<3;r++){
   int off=b+d*r;
   a[ai+27+off]=y[r];
   if(k==5||arm==2){
    int delta=(y[r]-sampleData[ib+27+(arm*6+k)*27+off])/2;
    err[ei+off]=delta;
   }
  }
  return;
 }
 if(k>0&&arm!=2){
  ivec3 dx=decode(p,true,false);
  for(int c=0;c<3;c++)err[ei-27+b+d*c]=dx[c];
 }
 int grad=0,loss=0;
 for(int q=0;q<9;q++){
  int off=start(q,d);
  int e=err[ei+off+d*(j/3)];
  grad+=e*a[ai+off+d*(j%3)];
  loss+=abs(e);
 }
 if(k==5&&j%3==0)hist[ob+108+j/3]=loss;
 int nw=clamp(w[wi+j]-8*sign(grad),-60,60);
 w[wi+j]=nw;
 hist[ob+k*9+j]=nw;
 hist[ob+54+k*9+j]=grad;
}
