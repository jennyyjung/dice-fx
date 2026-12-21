#include <cstdint>
#include <cmath>
#include <cstdio>
#include <vector>
#include <deque>
#include <algorithm>
#include <complex>
#include <limits>
using V=std::vector<double>; const double P=M_PI;
double db(double x){return 20*std::log10(std::max(x,1e-12));} double lin(double d){return std::pow(10,d/20);}
double peak(const V&v,size_t a=0,size_t b=SIZE_MAX){double m=0;for(size_t i=a;i<std::min(b,v.size());++i)m=std::max(m,std::fabs(v[i]));return m;}
double thd(const V&v,size_t a,size_t n,double f,double fs){ // residual after removing fundamental
  std::complex<double>c=0;for(size_t i=0;i<n;i++)c+=v[a+i]*std::polar(1.0,-2*P*f*i/fs);c*=2.0/n;double r=0;
  for(size_t i=0;i<n;i++){double y=v[a+i]-(c*std::polar(1.0,2*P*f*i/fs)).real();r+=y*y;}return 100*std::sqrt(r/n)/(std::abs(c)/std::sqrt(2));}
const double T=lin(-2),C=lin(-1);
double clip(double x){double a=std::fabs(x);if(a<=T)return x;return std::copysign(std::min(C,T+(C-T)*std::tanh((a-T)/(C-T))),x);}
struct Lim{double e=0,at,re,fs;int hold=0,H;Lim(double fs,double a,double r,double h):fs(fs){at=a>0?1-std::exp(-1/(a*fs)):1;re=1-std::exp(-1/(r*fs));H=h*fs;}
  double gr=0; double g(double x){double a=std::fabs(x);double want=a>T?db(a/T):0; if(want>=gr){gr+=at*(want-gr);hold=H;}else if(hold>0)hold--;else gr+=re*(want-gr); if(gr<1e-4)gr=0; return gr==0?1:lin(-gr);}};
struct Look{int N;V d;std::deque<std::pair<long,double>>q;double sum;V box;long n=0;double re,rel=1;Look(double fs):N(fs*.0015),d(N,0),sum(N),box(N,1),re(1-std::exp(-1/(.1*fs))){}
  double p(double x){double w=std::min(1.0,T/std::max(1e-12,std::fabs(x)));while(!q.empty()&&q.back().second>=w)q.pop_back();q.push_back({n,w});while(q.front().first<=n-N)q.pop_front();
   double m=q.front().second;rel=m<rel?m:rel+re*(m-rel);int k=n%N;sum+=rel-box[k];box[k]=rel;double y=d[k]*sum/N;d[k]=x;n++;return y;}};
int main(){
 for(double fs:{44100.,96000.}){ printf("== fs %.0f\n",fs); size_t n=2*fs;
  auto run=[&](const V&x,int m){V y(n);Lim L(fs,.001,.1,.02),I(fs,0,.1,.02);Look K(fs);for(size_t i=0;i<n;i++){double v=x[i];
    if(m==1)v=clip(v);if(m==2)v*=L.g(v);if(m==3)v=clip(v*L.g(v));if(m==4)v*=I.g(v);if(m==5)v=K.p(v);y[i]=v;}return y;};
  const char*nm[]={"none","clip only","limiter only 1ms","limiter+clip","instant limiter","look-ahead 1.5ms"};
  V sus(n),stray(n),quiet(n),low(n);
  for(size_t i=0;i<n;i++){double t=i/fs;sus[i]=lin(9)*std::sin(2*P*200*t);low[i]=lin(9)*std::sin(2*P*50*t);quiet[i]=lin(-2.01)*std::sin(2*P*200*t);
    stray[i]=lin(-12)*std::sin(2*P*200*t); double u=t-1; if(u>=0&&u<.0003)stray[i]+=lin(3)*std::sin(P*u/.0003);}
  for(int m=0;m<6;m++){V a=run(sus,m),b=run(stray,m),c=run(quiet,m),l=run(low,m);
   double nul=0;int lat=m==5?int(fs*.0015):0;for(size_t i=0;i+lat<n;i++)nul=std::max(nul,std::fabs(c[i+lat]-quiet[i]));
   size_t s=fs*1.002; double r1=0,r0=0;for(size_t i=s;i<s+size_t(.05*fs);i++){r1+=b[i+lat]*b[i+lat];r0+=stray[i]*stray[i];}
   printf("%-18s sus+9dB pk %6.2f thd200 %5.2f%% thd50 %5.2f%% | stray pk %6.2f duck-after(50ms) %5.2f dB | quiet null %g\n",nm[m],db(peak(a)),thd(a,fs,fs/2,200,fs),thd(l,fs,fs/2,50,fs),db(peak(b)),10*std::log10(r1/r0),nul);}
  // filter: TPT SVF, sine at cutoff
  for(double Q:{4.,10.}){ for(int comp=0;comp<3;comp++){double g=std::tan(P*1000/fs),k=1/Q,h=1/(1+g*(g+k)),s1=0,s2=0,pk=0,pkbass=0;
    for(int f=0;f<2;f++){s1=s2=0;for(size_t i=0;i<n;i++){double x=std::sin(2*P*(f?100:1000)*i/fs)*(comp==1?1/Q:1);double hp=(x-(g+k)*s1-s2)*h,b=g*hp+s1;s1=g*hp+b;double l=g*b+s2;s2=g*b+l;double y=l;if(comp==2)y=std::tanh(y);(f?pkbass:pk)=std::max(f?pkbass:pk,std::fabs(y));}}
    printf("LP Q%.0f %s: at cutoff %6.2f dB, at 100Hz %6.2f dB\n",Q,comp==0?"raw":comp==1?"1/Q comp":"post tanh",db(pk),db(pkbass));}}
  // delay loop
  for(double fb:{.35,.85}) for(int sat=0;sat<4;sat++){int D=fs*.25;V d(D,0);double dcx=0,dcy=0,R=1-2*P*10/fs,pk=0,dc=0;
    for(int mode=0;mode<2;mode++){std::fill(d.begin(),d.end(),0);dcx=dcy=0;double p=0,avg=0;size_t N=20*fs;for(size_t i=0;i<N;i++){double x=mode?0.1:std::sin(2*P*200*i/fs);double o=d[i%D],w=x+fb*o;if(sat&1)w=std::tanh(w);if(sat&2){double y=(1+R)/2*(w-dcx)+R*dcy;dcx=w;dcy=y;w=y;}d[i%D]=w;p=std::max(p,std::fabs(o));if(i>N-D)avg+=o/D;} (mode?dc:pk)=mode?avg:p;}
    printf("delay fb %.2f sat %d dcblock %d: peak %6.2f dB, 0.1 DC in -> %.4f DC out\n",fb,sat&1,sat>>1,db(pk),dc);}
  // crossfade: loop slice edges on a sine
  {int S=fs*.11337,X=fs*.004;V x(n);for(size_t i=0;i<n;i++)x[i]=std::sin(2*P*200*i/fs+1);
   for(int m=0;m<3;m++){V y;double st=0;for(int r=0;r<8;r++)for(int i=0;i<S;i++){double v=x[i];if(m&&r&&i<X){double a=double(i)/X,gi=m==1?a:std::sin(a*P/2),go=m==1?1-a:std::cos(a*P/2);v=gi*x[i]+go*x[S+i];}y.push_back(v);}
    for(size_t i=1;i<y.size();i++)st=std::max(st,std::fabs(y[i]-y[i-1]));printf("stutter xfade %s: max step %.3f (natural %.3f), peak %5.2f dB\n",m==0?"none":m==1?"linear":"equal-power",st,2*P*200/fs,db(peak(y)));}
   // worst case equal-power on in-phase material: 
   printf("equal-power worst case +%.2f dB\n",db(std::sqrt(2.)));}
 }
 // NaN persistence
 {double s=0;int bad=0;for(int i=0;i<48000;i++){double x=i==100?std::numeric_limits<double>::quiet_NaN():.1;s=.9*s+x;if(!std::isfinite(s))bad++;}printf("one NaN sample into 1-pole: %d of 48000 outputs invalid without state reset\n",bad);}
}
