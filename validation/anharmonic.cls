%% Anharmonic Labs / technical papers, edition 1
\NeedsTeXFormat{LaTeX2e}[2020-10-01]
\ProvidesClass{anharmonic}[2026/12/31 v1.1 Anharmonic Labs technical papers]
\LoadClass[10pt,a4paper]{article}
\RequirePackage[T1]{fontenc}
\RequirePackage[utf8]{inputenc}
\RequirePackage{amsmath,amsthm}
\IfFileExists{newtxmath.sty}{\RequirePackage[nohelv]{newtxtext}\RequirePackage{newtxmath}}{\RequirePackage{lmodern}}
\IfFileExists{tgheros.sty}{\RequirePackage[scale=.93]{tgheros}}{}

\renewcommand{\ttdefault}{lmtt}
\RequirePackage{microtype,graphicx,xcolor,booktabs,multicol,fancyhdr}
\RequirePackage[textwidth=504bp,top=60bp,bottom=55bp,headheight=22bp,headsep=12bp,footskip=26bp]{geometry}
\definecolor{ALink}{HTML}{151C26}
\definecolor{ALblue}{HTML}{1549AB}
\definecolor{ALred}{HTML}{C13A21}
\definecolor{ALgray}{HTML}{4B5667}
\definecolor{ALrule}{HTML}{CED5DE}
\RequirePackage[colorlinks=true,linkcolor=ALblue,urlcolor=ALblue,citecolor=ALblue]{hyperref}
\AtBeginDocument{\color{ALink}}
\setlength\parindent{1em}
\setlength\columnsep{18bp}
\setlength\multicolsep{5bp}
\setlength\emergencystretch{1.1em}
\setlength\parskip{0pt}
\raggedbottom
\newtheorem{proposition}{Proposition}
\newcommand{\ALseries}[3]{\gdef\ALid{#1}\gdef\ALshort{#2}\gdef\ALdate{#3}}
\ALseries{AL}{RESEARCH}{\today}
\newcommand{\ALsmall}{\sffamily\fontsize{8.7bp}{10.6bp}\selectfont}
\newcommand{\ALtag}{\ttfamily\fontsize{8.2bp}{10bp}\selectfont}
\newcommand{\ALmark}{\IfFileExists{figures/mark.pdf}{\includegraphics[width=15bp]{figures/mark.pdf}}{\textcolor{ALred}{\rule{13bp}{13bp}}}}
\pagestyle{fancy}\fancyhf{}
\fancyhead[L]{\raisebox{-3bp}{\ALmark}\hspace{6bp}{\fontsize{11bp}{12bp}\selectfont\bfseries ANHARMONIC}\hspace{3bp}{\ALtag LABS}}
\fancyhead[R]{}
\fancyfoot[L]{\ALtag\textcolor{ALgray}{\ALdate}}
\fancyfoot[R]{\ALtag\ALfolio{\value{page}}}
\renewcommand{\headrulewidth}{.7bp}
\renewcommand{\footrulewidth}{.3bp}
\newcommand{\ALtitle}[3]{%
 \hypersetup{pdftitle={#1},pdfauthor={#3}}%
 \noindent{\fontsize{27bp}{28bp}\selectfont\bfseries\raggedright #1\par}%
 \vspace{5bp}\noindent{\fontsize{13bp}{15bp}\selectfont\itshape #2\par}%
 \vspace{7bp}\noindent{\sffamily\bfseries #3\par}\vspace{3bp}}
\newcommand{\ALaffiliation}[3]{\noindent{\ALsmall #1\enspace\textcolor{ALred}{/}\enspace #2\hfill\textcolor{ALgray}{#3}\par}\vspace{7bp}}
\newcommand{\ALdisclosure}[1]{\noindent{\ALsmall\textcolor{ALblue}{\bfseries AI DISCLOSURE}\enspace #1\par}\vspace{7bp}}
\newcommand{\ALabstract}[1]{\noindent\begin{minipage}{\linewidth}
 \fontsize{10.1bp}{12bp}\selectfont\textcolor{ALred}{\ALsmall\bfseries ABSTRACT}\enspace #1
 \end{minipage}\par\vspace{9bp}}
\newcommand{\ALfolio}[1]{\ifnum#1<10 0\fi\number#1}
\newcommand{\ALsection}[2]{\refstepcounter{section}\phantomsection
 \addcontentsline{toc}{section}{\thesection\space #2}%
 \noindent{\ALtag\color{ALred}\MakeUppercase{#1}\par}\vspace{3bp}%
 \noindent{\fontsize{21bp}{23bp}\selectfont\bfseries\textcolor{ALred}{\ALfolio{\value{section}}}\hspace{10bp}#2\par}\vspace{10bp}}
\newcommand{\ALhead}[1]{\par\addvspace{7bp}\noindent{\sffamily\bfseries\fontsize{10.4bp}{12bp}\selectfont #1\par}\nobreak\vspace{2bp}\noindent\ignorespaces}
\newenvironment{ALcolumns}{\begin{multicols}{2}\raggedcolumns\fontsize{10.1bp}{12.15bp}\selectfont\noindent\ignorespaces}{\end{multicols}}
\newcommand{\ALwidth}{1}\newcommand{\ALfigure}[2]{\par\noindent\begin{minipage}{\linewidth}%
 \centering\includegraphics[width=\ALwidth\linewidth]{figures/#1.pdf}\par\vspace{4bp}%
 \par\raggedright\refstepcounter{figure}{\ALsmall\textcolor{ALblue}{\bfseries FIG.\ \thefigure}\enspace #2\par}%
 \vspace{4bp}{\color{ALrule}\hrule height .5bp}\end{minipage}\par\vspace{4bp}}
\newcommand{\ALtable}[3]{\par\smallskip\noindent\begin{minipage}{\linewidth}
 \refstepcounter{table}{\ALsmall\textcolor{ALblue}{\bfseries TABLE \thetable}\enspace #1\par}\vspace{3bp}%
 \fontsize{8.5bp}{10.2bp}\selectfont\sffamily\setlength{\tabcolsep}{2.2bp}%
 \begin{tabular*}{\linewidth}{@{\extracolsep{\fill}}#2@{}}\toprule
 #3\bottomrule\end{tabular*}\end{minipage}\par\smallskip}
\newcommand{\ALref}[3]{\par\begingroup\small\hangindent=1.65em\noindent\makebox[1.65em][l]{\textcolor{ALblue}{[#1]}}\href{#2}{#3}\par\endgroup\smallskip}
\newcommand{\ALbreak}{\clearpage}
\endinput
