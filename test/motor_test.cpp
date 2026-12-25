#include "../src/ayar.hpp"
#include "../src/kiyas.hpp"
#include "../src/izle.hpp"
#include <cstdio>
#include <fstream>
#include <iterator>
#include <random>
using namespace axg; int hata=0;
#define OK(x) do{ if(!(x)){printf("KALDI %d: %s\n",__LINE__,#x);hata++;} }while(0)
static std::string oku(const char*y){std::ifstream f(y,std::ios::binary);return std::string(std::istreambuf_iterator<char>(f),{});}
int main(){
  std::string s=oku("test/ornek_settings.txt"),p=oku("test/ornek_pdx_settings.txt"),e=s;
  OK(ayarOku(s,{"graphics","multi_sampling"})=="8"); OK(ayarOku(s,{"graphics","vsync"})=="yes"); OK(ayarOku(s,{"mapRenderingOptions","draw_shadows"})=="yes"); OK(ayarOku(s,{"graphics","draw_shadows"})==""); OK(ayarOku(s,{"language"})=="l_english"); OK(ayarOku(s,{"multi_sampling"})=="");
  OK(ayarOku(p,{"Graphics","vsync","enabled"})=="yes"); OK(ayarOku(p,{"Graphics","display_mode","value"})=="borderless_fullscreen"); OK(ayarOku(p,{"vsync","enabled"})=="");
  OK(ayarYaz(s,{"graphics","multi_sampling"},"2")); OK(s.size()==e.size()); int fark=0; for(size_t i=0;i<s.size();i++) fark+=s[i]!=e[i]; OK(fark==1); OK(ayarYaz(s,{"graphics","multi_sampling"},"8")); OK(s==e);
  OK(ayarYaz(s,{"graphics","vsync"},"no")&&ayarOku(s,{"graphics","vsync"})=="no"&&s.size()==e.size()-1); OK(ayarYaz(s,{"graphics","vsync"},"yes")&&s==e); OK(!ayarYaz(s,{"graphics","yokboyle"},"1")&&s==e);
  std::string q=p; OK(ayarYaz(q,{"Graphics","display_mode","value"},"windowed")&&q.find("value=\"windowed\"\r\n")!=std::string::npos);
  OK(!ayarBul("graphics={ multi_sampling",{"graphics","multi_sampling"}).var()); OK(!ayarBul("",{"a"}).var()); OK(!ayarBul("}}}={{",{"a"}).var());
  // kıyas: eğilim ayıklanmalı
  { std::vector<bool> a={0,1,1,0,0,1}; std::vector<double> h; for(int i=0;i<6;i++) h.push_back((60-2*i)*(a[i]?1.08:1)); auto r=kiyasHesap(h,a); OK(r.var&&std::fabs(r.kazanc-8)<.6&&r.belirsizlik<1); }
  { auto r=kiyasHesap({60,60},{0,1}); OK(!r.var); }
  auto kos=[&](double kaz,double gurultu,int dur,bool yukle){ Kiyaslayici k; std::mt19937 g(5); std::normal_distribution<double> nd(0,gurultu); double gun=0; int64_t b=oyunSaatine(1938,1,1,0); for(double t=0;t<900&&!k.bitti&&!k.kayitDegisti;t+=.5){ double hz=(55-t*.01)*(k.acikOlmali()?1+kaz:1)*(1+nd(g)); if(dur&&t>150&&t<150+dur) hz=0; gun+=hz*.5/60; if(yukle&&t>200){Satir y;y.gunSaniyesi=3600+(int)t;y.tarihYok=true;k.satir(y);} Satir s; s.gunSaniyesi=3600+(int)t; s.tarihVar=true; s.oyunSaati=b+(int64_t)(gun*24); k.satir(s);} return k; };
  { auto k=kos(.08,.05,0,false); auto r=k.sonuc(); OK(k.bitti&&std::fabs(r.kazanc-8)<1.5&&r.kazanc>r.belirsizlik); printf("kiyas %%8 gercek: %.1f +- %.1f\n",r.kazanc,r.belirsizlik); }
  { auto k=kos(0,.05,0,false); auto r=k.sonuc(); OK(k.bitti&&std::fabs(r.kazanc)<1.5); printf("kiyas %%0 gercek: %.1f +- %.1f\n",r.kazanc,r.belirsizlik); }
  { auto k=kos(.08,.02,25,false); OK(k.bitti&&k.tekrar==1&&std::fabs(k.sonuc().kazanc-8)<2); }
  { auto k=kos(.08,.02,0,true); OK(k.kayitDegisti&&!k.bitti); }
  // izleme
  auto iz=[&](auto f){ OlayBulucu o; int64_t b=oyunSaatine(1938,1,1,0); for(int t=0;t<600;t++){ IzOrnek x; x.t=t; x.modem=1; x.dis=20; x.bosMB=6000; x.arkaCpu=3; x.saat=110; x.oyunSaati=b+t*20; f(t,x); o.ornek(x);} return o.olaylar; };
  OK(iz([](int,IzOrnek&){}).empty());
  { auto v=iz([](int t,IzOrnek&x){ if(t>=200&&t<215){x.modem=t%2?-1:180;x.dis=-1;} }); OK(v.size()==1&&!strcmp(v[0].tur,"wifi")&&std::fabs(v[0].bas-200)<3&&v[0].tepe==180&&!v[0].suruyor); }
  { auto v=iz([](int t,IzOrnek&x){ if(t>=200&&t<230) x.dis=400; }); OK(v.size()==1&&!strcmp(v[0].tur,"disari")&&v[0].tepe==400); }
  { auto v=iz([](int t,IzOrnek&x){ if(t==200) x.dis=-1; }); OK(v.empty()); }  // tek kayıp olay değildir
  { auto v=iz([](int t,IzOrnek&x){ if(t>=200) x.bosMB=300; }); OK(v.size()==1&&!strcmp(v[0].tur,"ram")&&v[0].suruyor); }
  { auto v=iz([](int t,IzOrnek&x){ if(t>=300) x.saat=60; }); OK(v.size()==1&&!strcmp(v[0].tur,"isi")); }
  { int64_t b=oyunSaatine(1938,1,1,0); auto v=iz([&](int t,IzOrnek&x){ x.oyunSaati=b+(t<200?t:t<222?200:t-22)*20; }); OK(v.size()==1&&!strcmp(v[0].tur,"oyun")&&std::fabs(v[0].tepe-22)<3&&!v[0].suruyor); }
  { auto v=iz([](int,IzOrnek&x){ x.modem=-2; x.dis=-2; x.oyunSaati=0; }); OK(v.empty()); }
  printf(hata?"%d HATA\n":"motor testleri gecti\n",hata); return hata;
}
