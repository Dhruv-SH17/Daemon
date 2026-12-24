#include "trading_system.hpp"
#include "pipeline.hpp"
#include "exchange.hpp"
#include <cstdio>
#include <cstdlib>
#define CHECK(c) do{ if(!(c)){ std::printf("FAILED %s line %d seed %u step %d\n",#c,__LINE__,seed,step); std::exit(1);} }while(0)
int main(){
  for(unsigned seed=1;seed<=20;++seed){
    SimExchange ex(seed,3); TradingSystem<SimExchange> sys(ex,3,{},{});
    std::mt19937 r(seed*7); std::uint64_t now=1; int step=0; std::int64_t worst=0; std::uint64_t fills=0;
    auto pump=[&]{ while(!ex.events.empty()){ auto e=ex.events.front(); ex.events.pop_front(); fills+=std::holds_alternative<Filled>(e); sys.on_order_event(e,now);} };
    std::vector<std::byte> late;
    for(;step<20000;++step){
      now+=20000; auto p=ex.next_packet(now);
      bool a=r()%50, b=r()%50;             // each line loses 2%
      if(a) sys.on_packet(p,now);
      if(!late.empty()){ sys.on_packet(late,now); late.clear(); }
      if(b){ if(r()%4==0) late=p; else sys.on_packet(p,now); }
      sys.on_timer(now); pump();
      for(int i=0;i<3;++i){ CHECK(sys.orders().position(i)==ex.position(i)); CHECK(sys.strategy().position(i)==ex.position(i)); worst=std::max<std::int64_t>(worst,std::abs(ex.position(i)));
        CHECK(sys.strategy().pnl(i,0)==(double)ex.cash(i)); }
    }
    CHECK(!sys.orders().halted()); CHECK(worst<=50);
    int valid=0; double pnl=0; for(int i=0;i<3;++i){ valid+=sys.books().valid(i); auto t=ex.bbo(i); if(sys.books().valid(i)&&late.empty()) CHECK(sys.books().bbo(i)==t); pnl+=sys.strategy().pnl(i,(t.bid+t.ask)/2.0);} 
    auto&s=sys.feed_stats();
    if(seed<6)std::printf("seed %u valid %d lost %lu dup %lu fills %lu msgs %lu blocked %lu worst pos %ld pnl %.0f\n",seed,valid,s.lost,s.duplicates,fills,ex.messages,sys.orders().blocked(),worst,pnl);
  }
}
