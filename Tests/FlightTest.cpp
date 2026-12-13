#include "../Source/SpacePelmen/Flight.h"
#include <cassert>
#include <cstdio>
#include <set>
using namespace Echo;
int main(){
 std::set<unsigned> ends;
 int runs=0,low=0,high=0;
 for(unsigned mask=0;mask<128;mask++){
  Game g;int k=0;
  while(g.s.index<Count-1){
   assert(g.validate());int before=g.s.index;
   for(int i=0;i<6;i++)g.tick(.1);
   int choice=0;
   if(g.card().kind==Kind::Choice)choice=(mask>>k++)&1;

   if(g.card().kind==Kind::Tune){
    g.s.tuned=0;assert(!g.act(0));g.s.tuned=g.card().target;
   }
   for(int i=0;i<70 && (g.s.energy<g.cost()||g.card().kind==Kind::Circuit);i++){
    g.tap();if(g.s.index!=before)break;g.tick(.22);
   }
   if(g.s.index==before){
    if(g.card().kind==Kind::Pressure){
     double original=g.s.energy;
     assert(!g.act(0));assert(!g.measure((g.gauge()+1)%3));assert(g.s.energy==original);assert(g.measure(g.gauge()));
    }else if(g.card().kind==Kind::Packet){
     assert(!g.act(0));assert(!g.selectPacket((g.packet()+1)%3));assert(!g.selectPacket((g.packet()+2)%3));assert(g.selectPacket(g.packet()));
    }else{assert(g.act(choice));assert(!g.act(choice));}
    for(int i=0;i<100&&g.s.queued;i++){g.tick(.1);assert(!g.act(0));}
   }
   assert(g.s.index==before+1);
   if(before==FirstBurn)assert(g.s.peri==265);
   if(before==Approach)assert(g.s.peri==315);
   if(before==Reserve)assert(g.light()>.99);
   if(before==FinishBurn){assert(g.s.peri==(g.has(High)?410.:360.));assert(g.s.fuel>0);}
   assert(g.validate());
  }
  assert(g.s.cargo==1&&g.has(Patch)&&g.has(Safe)&&g.has(Voices)&&g.has(Relay)&&g.has(Tug));assert(k==7);
  if(g.has(High))high++;else low++;
  ends.insert(g.s.flags*4+g.s.cargo);runs++;
 }
 Game g;g.s.index=Eclipse;int night=0;
 for(int i=0;i<360;i++){g.s.phase=i/360.;if(g.light()==0){night++;assert(g.solar()==0);}assert(g.speed()>7&&g.speed()<8.5);}
 assert(night>40&&night<180);
 g.s.index=-1;assert(!g.validate());g.s.index=Count;assert(!g.validate());
 g=Game{};g.s.index=Horizon;g.s.energy=30;assert(g.act(0));
 double e=g.s.energy;
 for(int i=0;i<10000;i++){assert(!g.act(0));assert(!g.tap());}
 assert(g.s.energy==e);assert(ends.size()==128);
 std::printf("%d paths, %zu choice histories, %d low orbits, %d high orbits, %d eclipse samples. OK\n",runs,ends.size(),low,high,night);
}
