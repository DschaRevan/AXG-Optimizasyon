#include "../src/hiz.hpp"
#include <cstdio>
#include <fstream>
#include <sstream>
using namespace axg; int hata=0;
#define OK(x) do{ if(!(x)){printf("KALDI %d: %s\n",__LINE__,#x);hata++;} }while(0)
static Satir S(int sn,int64_t h){Satir s;s.gunSaniyesi=sn%86400;s.tarihVar=h>=0;s.oyunSaati=h<0?0:h;return s;}
static bool yakin(double a,double b,double y){return std::fabs(a-b)<=b*y;}
int main(int c,char**v){
  Satir s; std::string l="[07:59:41][1936.01.04.17]: HOI4TR";
  OK(satirCoz(l.data(),l.size(),s)&&s.tarihVar&&s.gunSaniyesi==28781&&s.oyunSaati==oyunSaatine(1936,1,4,17));
  l="[10:37:35.478][1936.01.01.13]: Kick"; OK(satirCoz(l.data(),l.size(),s)&&s.tarihVar);
  l="[07:57:48][no_game_date]: x"; OK(satirCoz(l.data(),l.size(),s)&&!s.tarihVar&&s.gunSaniyesi>0);
  for(const char*k:{"","[","[07:","\tStart-date: 1936.1.1.12","[99:99:99][1936.01.01.01]","[07:59:41][1936.13.01.01]: a","[07:59:41][1936."}){l=k;satirCoz(l.data(),l.size(),s);OK(!s.tarihVar);}
  OK(tarihYaz(oyunSaatine(1938,12,31,23))=="1938.12.31"); OK(tarihYaz(oyunSaatine(1936,3,1,0))=="1936.03.01");
  int64_t b=oyunSaatine(1936,1,1,12);
  { HizOlcer h; for(int i=0;i<400&&h.durum!=HizOlcer::Bitti;i+=2) h.satir(S(1000+i,b+i*24)); OK(h.durum==HizOlcer::Bitti&&yakin(h.hiz,60,.02)); }          // 1 gün/sn
  { HizOlcer h; for(int i=0;i<400&&h.durum!=HizOlcer::Bitti;i+=3) h.satir(S(86300+i,b+i*12)); OK(h.durum==HizOlcer::Bitti&&yakin(h.hiz,30,.03)); }         // gece yarısı
  { HizOlcer h; int i=0; for(;i<60;i+=2) h.satir(S(1000+i,b+i*24)); int64_t d=b+i*24; for(int k=0;k<400&&h.durum!=HizOlcer::Bitti;k+=2) h.satir(S(1100+k,d+k*24)); OK(h.yenidenBasladi==1&&yakin(h.hiz,60,.02)); } // duraklatma
  { HizOlcer h; for(int i=0;i<60;i+=2) h.satir(S(1000+i,b+i*24)); int64_t d=oyunSaatine(1942,2,1,0); for(int k=0;k<400&&h.durum!=HizOlcer::Bitti;k+=2) h.satir(S(1090+k,d+k*12)); OK(h.yenidenBasladi==1&&yakin(h.hiz,30,.02)&&tarihYaz(h.basSaat).substr(0,4)=="1942"); } // yeni kayıt
  { HizOlcer h; for(int i=0;i<60;i+=2) h.satir(S(1000+i,b+i*24)); Satir y; y.gunSaniyesi=1070; y.tarihYok=true; h.satir(y); OK(h.durum==HizOlcer::Bekliyor); int64_t d=b+70*24; for(int k=0;k<400&&h.durum!=HizOlcer::Bitti;k+=2) h.satir(S(1130+k,d+k*12)); OK(h.yenidenBasladi==1&&yakin(h.hiz,30,.02)); } // menüden yakın tarihli kayıt
  { HizOlcer h; for(int i=0;i<100;i++) h.satir(S(1000+i,b)); OK(h.durum==HizOlcer::Bekliyor); for(int i=0;i<400&&h.durum!=HizOlcer::Bitti;i+=2) h.satir(S(1100+i,b+1+i*24)); OK(yakin(h.hiz,60,.02)&&h.yenidenBasladi==0);} // önce duruyor
  { std::vector<double> p; for(int i=0;i<1000;i++) p.push_back(i%2?20:24); p[500]=-1; auto o=pingOzetle(p); OK(o.giden==1000&&o.gelen==999&&yakin(o.kayip,.1,.01)&&yakin(o.dalga,4,.01)); }
  { auto o=pingOzetle({}); OK(o.gelen==0); auto q=pingOzetle({-1,-1}); OK(q.kayip==100); }
  if(c>1){ std::ifstream f(v[1]); HizOlcer h; std::string z; int t=0; while(std::getline(f,z)) if(satirCoz(z.data(),z.size(),s)){t+=s.tarihVar;h.satir(s);} printf("gercek log: %d tarihli satir, son tarih %s, durum %d\n",t,tarihYaz(h.sonTarih()).c_str(),h.durum); }
  printf(hata?"%d HATA\n":"hiz testleri gecti\n",hata); return hata;
}
