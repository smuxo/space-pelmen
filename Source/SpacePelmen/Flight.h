#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

#include "Chronicle.h"

namespace Echo {
constexpr double Pi2 = 6.283185307179586;
constexpr double Earth = 6371.0;
constexpr double Mu = 398600.4418;
struct State {
 int index=0, quality=2, fps=60, priority=0, cargo=0;
 unsigned flags=0;
 double phase=.06, energy=3, heat=18, peri=198, fuel=70, dv=0, elapsed=0, lock=0, sweep=0, tuned=.1, until=0;
 bool queued=false, nearView=false, shadows=true, rays=true, automatic=true;
 double zoom=1;
};
struct Point {double x,y,z;};
struct Game {
 State s;
 double delay=0, hint=0, pulse=0, added=0;
 int feedback=0;
 const Card& card() const {return Story[s.index];}
 bool has(unsigned f) const {return (s.flags&f)!=0;}
 double cap() const {return has(Cell)?55:32;}
 double axis() const {return Earth+(s.peri+420)*.5;}
 double period() const {return Pi2*std::sqrt(std::pow(axis(),3)/Mu);}
 Point position() const {
  double a=axis(), e=(420-s.peri)/(2*a), m=s.phase*Pi2, u=m;
  for(int i=0;i<5;i++) u-=(u-e*std::sin(u)-m)/(1-e*std::cos(u));
  double x=a*(std::cos(u)-e),y=a*std::sqrt(1-e*e)*std::sin(u);
  return {y*.9781476,x,y*.20791169};
 }
 double speed() const {auto p=position();return std::sqrt(Mu*(2/std::sqrt(p.x*p.x+p.y*p.y+p.z*p.z)-1/axis()));}
 double light() const {
  auto p=position();
  double dot=(-.48*p.x+.8*p.y+.36*p.z)/std::sqrt(.48*.48+.8*.8+.36*.36);
  if(dot>=0)return 1;
  double h=std::sqrt(std::max(0.,p.x*p.x+p.y*p.y+p.z*p.z-dot*dot));
  double t=std::clamp(.5+(h-Earth)/(-dot*.0093),0.,1.);
  return t*t*(3-2*t);
 }
 double marker() const {return .5+.5*std::sin(s.sweep*2.35);}
 double band() const {return has(Antenna)?.125:.085;}
 int gauge() const {return has(Scout)?2:has(Record)?1:0;}
 int reading(int channel) const {return channel==gauge()?82:(channel+1)%3==gauge()?101:113;}
 bool measure(int channel){
  if(card().kind!=Kind::Pressure||channel<0||channel>2||delay>0)return false;
  if(channel!=gauge()){note(reading(channel)==101?7:8);return false;}
  if(s.energy<cost()){note(6);return false;}
  s.energy-=cost();advance();return true;
 }
 double solar() const {return (s.index<Eclipse?0.:has(Array)?1.34:.76)*light();}
 double output() const {return solar()*(s.priority==1?1.:s.priority==2?.5:.8)+(s.index>=Eclipse?.16:0.)+(s.index>Recovery?.012*s.heat:0.);}
 double cool() const {return (s.index>Radiator?7.:3.4)*(s.priority==2?1.8:s.priority==1?.7:1.);}
 double burnCost(double goal) const {
  double r=Earth+420, b=Earth+(420+goal)*.5;
  return 1000*(std::sqrt(Mu*(2/r-1/b))-std::sqrt(Mu*(2/r-1/axis())));
 }
 double burnFuel(double vel) const {return (1780+s.fuel-(has(FrameOff)?150:0))*(1-std::exp(-vel/(220*9.80665)));}
 int cost() const {
  int value=card().cost;
  if(s.index==Sensors&&has(Scout))value-=5;
  if(s.index==Tow&&has(Valve))value-=4;
  if(s.index==Mirror&&has(FrameKept))value-=6;
  if(s.index==Capsule&&has(Tower))value-=4;
  if(s.index==Sensors&&has(Rescue))value-=2;
  if(s.index==Capsule&&has(Shared))value+=3;
  return value;
 }
 double targetPeri() const {return s.index==FirstBurn?265.:s.index==Approach?315.:has(High)?410.:360.;}
 bool isBurn() const {return s.index==FirstBurn||s.index==Approach||s.index==FinishBurn;}
 int packet() const {return has(Record)?0:has(Shared)?1:2;}
 bool selectPacket(int n){
  if(s.index!=Replay||delay>0||n<0||n>2)return false;
  if(n!=packet()){note(n==(packet()+1)%3?10:11);return false;}
  advance();return true;
 }
 void note(int code){feedback=code;hint=2.1;}
 void advance(int choice=0){
  if(s.index==Count-1)return;
  s.flags|=choice?card().b:card().a;
  if(s.index==Eclipse && has(Cell))s.energy=std::min(cap(),s.energy+16);
  if(isBurn()){
   double goal=targetPeri(), v=burnCost(goal);
   s.fuel-=burnFuel(v);s.dv+=v;s.peri=goal;
  }
  if(s.index==BuildScout||s.index==Salvage)s.heat=std::min(91.,s.heat+32.);
  if(s.index==Radiator)s.heat=std::max(43.,s.heat);
  if(s.index==Capsule)s.cargo=1;
  ++s.index;s.lock=0;s.queued=false;s.until=0;s.tuned=card().target>.5?.14:.86;
  hint=0;feedback=0;delay=.42;
 }
 bool tap(){
  if(delay>0||s.queued||s.index==Count-1||s.index==0)return false;
  if(s.heat>=94){note(2);return false;}
  bool good=card().kind==Kind::Circuit && std::abs(marker()-card().target)<.145;
  if(card().kind==Kind::Circuit){
   s.lock=std::min(1.,s.lock+(good?.55:.21));note(good?3:4);
  }
  if(card().kind!=Kind::Circuit&&s.energy>=cap()-.01){note(9);return false;}
  s.heat=std::min(100.,s.heat+(good?2.:5.));
  added=std::min(cap()-s.energy,good?5.:3.);s.energy+=added;
  pulse=.26;delay=.107;
  if(card().kind==Kind::Circuit && s.lock>.999)advance();
  return true;
 }
 bool act(int choice){
  if(delay>0||s.queued||s.index==Count-1||choice<0||choice>1||(choice && !card().right[0]))return false;
  if(card().kind==Kind::Pressure||card().kind==Kind::Packet)return false;
  if(card().kind==Kind::Circuit)return tap();
  if(isBurn()&&burnFuel(burnCost(targetPeri()))>s.fuel){note(5);return false;}
  if(card().kind==Kind::Tune && std::abs(s.tuned-card().target)>band()){note(1);return false;}
  if(s.energy+1e-6<cost()){note(6);return false;}
  s.energy=std::max(0.,s.energy-cost());
  if(card().kind==Kind::Window){
   s.queued=true;s.until=std::fmod(card().target-s.phase+1.,1.)*period();delay=.35;return true;
  }
  advance(choice);return true;
 }
 void tick(double dt){
  dt=std::clamp(dt,0.,.25);
  delay=std::max(0.,delay-dt);hint=std::max(0.,hint-dt);pulse=std::max(0.,pulse-dt);
  if(s.index==0)return;
  s.sweep=std::fmod(s.sweep+dt,Pi2/2.35);
  double step=dt*32.;
  if(s.queued)step=std::min(s.until,dt*std::max(160.,period()/6.));
  s.phase=std::fmod(s.phase+step/period(),1.);s.elapsed+=step;
  s.energy=std::min(cap(),s.energy+output()*dt);
  s.heat=std::max(0.,s.heat-cool()*dt);
  if(s.queued){s.until-=step;if(s.until<=1e-7){s.phase=card().target;advance();}}
 }
 bool validate() const {
  if(s.index<0||s.index>=Count||s.quality<0||s.quality>3||s.priority<0||s.priority>2||s.cargo<0||s.cargo>2)return false;
  if(s.fps!=30 && s.fps!=60 && s.fps!=90)return false;
  for(double v:{s.phase,s.energy,s.heat,s.peri,s.fuel,s.dv,s.elapsed,s.lock,s.sweep,s.tuned,s.until,s.zoom}) if(!std::isfinite(v))return false;
  return s.phase>=0&&s.phase<1&&s.energy>=0&&s.energy<=cap()&&s.heat>=0&&s.heat<=100&&s.fuel>=0&&s.fuel<=70&&s.peri>=198&&s.peri<=420&&s.zoom>=.75&&s.zoom<=1.35&&s.tuned>=0&&s.tuned<=1&&s.until>=0&&s.until<=period()&&(!s.queued||card().kind==Kind::Window);
 }
};
}
