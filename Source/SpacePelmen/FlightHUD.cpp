#include "Pelmen.h"
#include "Engine/Canvas.h"
#include "Camera/PlayerCameraManager.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "Engine/Texture2D.h"
#include "Kismet/GameplayStatics.h"
#include "ProceduralMeshComponent.h"

namespace Cabin {
const FLinearColor Ink(.008,.015,.024,1),Panel(.015,.031,.048,.975),Card(.032,.063,.083,1),Mint(.44,.9,.78,1),Paper(.88,.93,.95,1),Grey(.43,.58,.64,1),Gold(1,.58,.22,1),Dim(.064,.12,.15,1);
FString Str(const char* UTF){return FString(UTF8_TO_TCHAR(UTF));}
FString Toggle(bool On){return On?TEXT("Вкл"):TEXT("Выкл");}
}
using namespace Cabin;

void AFlightHUD::Box(float X,float Y,float Width,float Height,FLinearColor C){
 if(Width>0&&Height>0)DrawRect(C,X*Unit,Y*Unit,Width*Unit,Height*Unit);
}
void AFlightHUD::Label(const FString& S,float X,float Y,float Size,FLinearColor C,float Width,bool Center){
 if(S.IsEmpty())return;
 auto* Font=GEngine->GetLargeFont();
 float A=0,B=0;GetTextSize(S,A,B,Font,1);
 float Scale=Size*Unit/FMath::Max(B,1.f);
 if(Width>0&&A>0)Scale=FMath::Min(Scale,Width*Unit/A);
 float Offset=Center?(Width*Unit-A*Scale)*.5f:0;
 DrawText(S,C,X*Unit+Offset,Y*Unit+(Size*Unit-B*Scale)*.5f,Font,Scale,false);
}
float AFlightHUD::Paragraph(const FString& Text,float X,float Y,float Width,float Size,FLinearColor C,bool Render){
 TArray<FString> Words;Text.ParseIntoArrayWS(Words);
 FString Line;float Height=0;
 for(const FString& Word:Words){
  FString Next=Line.IsEmpty()?Word:Line+TEXT(" ")+Word;
  float A=0,B=0;GetTextSize(Next,A,B,GEngine->GetLargeFont(),1);
  if(!Line.IsEmpty()&&A*Size>Width*B){
   if(Render)Label(Line,X,Y+Height,Size,C,Width);
   Height+=Size*1.25f;Line=Word;
  }else Line=Next;
 }
 if(!Line.IsEmpty()){if(Render)Label(Line,X,Y+Height,Size,C,Width);Height+=Size*1.25f;}
 return Height;
}
void AFlightHUD::Button(int32 Id,const FString& Title,float X,float Y,float Width,float Height,bool Active,bool Muted){
 bool Held=Pilot->Capture==Id;
 FLinearColor Fill=Active?Mint:Card;
 if(Held)Fill=Active?FLinearColor(.29,.72,.62):Dim;
 if(Muted)Fill=Panel;
 Box(X+3,Y,Width-6,Height,Fill);Box(X,Y+3,3,Height-6,Fill);Box(X+Width-3,Y+3,3,Height-6,Fill);
 Label(Title,X+7,Y+(Height-17)*.5,17,Active&&!Muted?Ink:Muted?Grey:Paper,Width-14,true);
 Pilot->Buttons.Add({Id,FBox2D(FVector2D(X,Y)*Unit,FVector2D(X+Width,Y+Height)*Unit)});
}
FString AFlightHUD::Narrative(int32 Index) const {
 const auto& G=Pilot->G;
 FString Text=Str(Echo::Story[Index].text);
 if(Index==Echo::Eclipse)Text=TEXT("До ремонта двигателя надо пережить ночь. ")+Text;
 if(Index==Echo::BuildScout)Text=TEXT("Пресс отработал. К моему удивлению, получился корпус. ")+Text;
 if(Index==Echo::FirstBurn)Text=(G.has(Echo::Valve)?TEXT("Поставил клапан с обломка. "):TEXT("Собрал временный клапан по чертежу из журнала. "))+Text;
 
 if(Index==Echo::Tables)Text=TEXT("Лида: «Давление падает где надо. Это он». ")+Text;
 if(Index==Echo::Capsule)Text=(G.has(Echo::Shared)?TEXT("Все семь симуляций прошли. "):TEXT("Проверка у Лиды прошла. "))+Text;
 if(Index==Echo::Replay)Text=TEXT("Капсула внизу. ")+Text;
 if(Index==Echo::Catalog)Text=(G.has(Echo::Array)?TEXT("Крыло раскрылось. "):TEXT("Подключил запасную батарею. "))+Text;
 if(Index==Echo::Stove&&G.has(Echo::Scout))Text=TEXT("Разведчик видит горячие башни. ")+Text;
 if(Index==Echo::Recorder)Text=(G.has(Echo::Record)?TEXT("Журнал цел. "):TEXT("Восстановил часть журнала по копии в клапане. "))+Text;
 if(Index==Echo::Proof&&G.has(Echo::Tower))Text=TEXT("Башня передала вашу метку. ")+Text;
 if(Index==Echo::Horizon)Text=TEXT("Перигей теперь 265 км. ")+Text;
 if(Index==Echo::Mirror)Text=(G.has(Echo::FrameKept)?TEXT("Из рамы вышло отличное зеркало. "):TEXT("Снял фольгу с упаковки. Правда, маленькая. "))+Text;
 if(Index==Echo::Sensors&&G.has(Echo::Scout))Text=TEXT("Разведчик подтверждает: бак нагрелся. ")+Text;
 if(Index==Echo::Replay&&G.has(Echo::Record))Text=TEXT("В журнале старый приказ № 480. ")+Text;
 if(Index==Echo::Sunrise)Text=(G.has(Echo::Shared)?TEXT("Получили подтверждение из всех семи убежищ. "):TEXT("На первой печи проверила лично. "))+Text;
 if(Index==G.s.index&&G.isBurn())Text+=FString::Printf(TEXT(" %.1f м/с · %.1f кг топлива."),G.burnCost(G.targetPeri()),G.burnFuel(G.burnCost(G.targetPeri())));
 if(Index==Echo::Open){
  Text=G.has(Echo::High)?TEXT("Держимся на 410 км. Вниз пока не собираемся."):TEXT("Держимся на 360 км. Есть запас для следующего рейса.");
  Text+=G.has(Echo::Shared)?TEXT(" Семь укрытий вышли на связь."):TEXT(" Лида читает нам вслух первую сводку без аварий.");
  Text+=TEXT(" Земля за ночь не позеленеет. Но её больше не варят. Снизу спрашивают, когда ужин. Я ответил: «Две порции уже у вас. Остальные пока держат нам связь»."); 
 }
 return Text;
}
void AFlightHUD::DrawHUD(){
 Super::DrawHUD();
 Pilot=Cast<AFlightPilot>(PlayerOwner);
 if(!Pilot||!Pilot->Stage||!Canvas||Canvas->SizeX<=0||Canvas->SizeY<=0)return;
 Unit=FMath::Min(Canvas->SizeX/400.f,Canvas->SizeY/730.f);
 W=Canvas->SizeX/Unit;H=Canvas->SizeY/Unit;
 Top=FMath::Max(26.f,H*.042f);Bottom=H-FMath::Max(21.f,H*.035f);
 Pilot->Buttons.Reset();
 if(Pilot->Panel==0)Main();else Overlay();
}
void AFlightHUD::Main(){
 const auto& G=Pilot->G;const auto& S=G.s;const auto& Event=G.card();
 float Width=FMath::Min(W-32.f,510.f),X=(W-Width)/2;
 Label(TEXT("SPACEPELMEN"),X,Top,19,Paper,Width-125);
 Label(FString::Printf(TEXT("%02d   /   %s"),Event.act,*Str(Echo::Acts[Event.act-1])),X,Top+27,12,Mint,Width-125);
 Button(6,TEXT("Журнал"),X+Width-124,Top,75,42);
 Button(5,TEXT("II"),X+Width-43,Top,43,42);
 float T=Top+62;
 Label(FString::Printf(TEXT("%.2f км/с"),G.speed()),X,T,16,Paper,104);
 Label(FString::Printf(TEXT("Свет  %.0f%%"),100*G.light()),X+Width-109,T,16,G.light()>.2?Gold:Grey,109,true);
 for(int I=0;I<6;I++)Box(X+I*Width/6,Top+51,Width/6-4,1.4,I<Event.act?Mint:Dim);
 float Foot=Bottom-60,Actions=Foot-59;
 bool End=Event.kind==Echo::Kind::End;
 bool Meter=Event.kind==Echo::Kind::Tune||Event.kind==Echo::Kind::Circuit||S.queued;
 FString Body=Narrative(S.index);
 float Size=17.5,TextHeight=Paragraph(Body,0,0,Width-32,Size,Paper,false);
 float Limit=FMath::Min(H*.26f,Actions-H*.435f-83-(Meter?53.f:0));
 while(TextHeight>Limit&&Size>13){Size-=.5;TextHeight=Paragraph(Body,0,0,Width-32,Size,Paper,false);}
 float Y=Actions-TextHeight-85-(Meter?53:0);
 float Switch=Y-49;
 if(Pilot->Stage->Blend<.99f){
  float SX=X+Width*.91f,SY=FMath::Lerp(Top+91,Switch,.22f);
  for(int I=16;I>=1;--I){
   float R=I*2.35f;FLinearColor Shade(1.f,.48f,.13f,(1.f-Pilot->Stage->Blend)*.009f*(17-I)/5.f);
   Canvas->K2_DrawPolygon(nullptr,FVector2D(SX,SY)*Unit,FVector2D(R,R)*Unit,36,Shade);
  }
  Canvas->K2_DrawPolygon(nullptr,FVector2D(SX,SY)*Unit,FVector2D(4,4)*Unit,24,FLinearColor(1.f,.88f,.58f,1.f-Pilot->Stage->Blend));
 }
 if(Pilot->Stage->Blend<.5f&&S.index!=1){
  FVector2D Pix;
  FVector World=Pilot->Stage->Ship->GetComponentLocation();
  FVector Cam=Pilot->PlayerCameraManager->GetCameraLocation();
  FVector Dir=World-Cam;
  double Fraction=FMath::Clamp(-FVector::DotProduct(Cam,Dir)/FMath::Max(Dir.SizeSquared(),1.),0.,1.);
  if((Cam+Dir*Fraction).Size()>9800 && Pilot->ProjectWorldLocationToScreen(World,Pix)){
   float U=float(Pix.X)/Unit,V=float(Pix.Y)/Unit;
   if(V>Top+76&&V<Switch-5){Box(U-3,V-.65,6,1.3,Paper);Box(U-.65,V-3,1.3,6,Paper);}
  }
 }
 Button(3,TEXT("Земля"),X,Switch,Width*.5f-3,40,!S.nearView);
 Button(4,TEXT("Станция"),X+Width*.5f+3,Switch,Width*.5f-3,40,S.nearView);
 Box(X,Y,Width,Foot-Y-7,Panel);Box(X,Y,Width,1.5,Dim);
 Label(Str(Event.voice),X+16,Y+11,12,Mint,Width-32);
 Label(Str(Event.title),X+16,Y+30,25,Paper,Width-32);
 Paragraph(Body,X+16,Y+64,Width-32,Size,Paper);
 float L=X+17,Range=Width-34;
 if(Meter){
  float CY=Actions-34;
  Box(L,CY,Range,5,Dim);
  if(S.queued){
   Box(L,CY,Range*float(1-S.until/G.period()),5,Mint);
  }else{
   double Marker=Event.kind==Echo::Kind::Tune?S.tuned:G.marker();
   double Delta=Event.kind==Echo::Kind::Tune?G.band():.145;
   Box(L+Range*(Event.target-Delta),CY-3,Range*2*Delta,11,Mint);
   Box(L+Range*Marker-2,CY-9,4,23,Gold);
   if(Event.kind==Echo::Kind::Tune)Pilot->Buttons.Add({8,FBox2D(FVector2D(L,CY-21)*Unit,FVector2D(L+Range,CY+22)*Unit)});
   else Box(L,CY+19,Range*S.lock,2,Mint);
  }
 }
 if(S.queued){
  Label(FString::Printf(TEXT("Команда принята    ·    %.1f с"),S.until/FMath::Max(160.,G.period()/6)),X+12,Actions+13,18,Mint,Width-24,true);
 }else if(End){
  Button(6,TEXT("Журнал"),X+9,Actions,Width*.5f-13,45,true);
  Button(23,Pilot->Confirm>0?TEXT("Подтвердить"):TEXT("Новый полёт"),X+Width*.5f+4,Actions,Width*.5f-13,45);
 }else if(Event.kind==Echo::Kind::Packet){
  const TCHAR* Choices[]={TEXT("482 · 06:13"),TEXT("480 · 06:13"),TEXT("483 · 05:58")};
  for(int I=0;I<3;I++)Button(50+I,Choices[(I-G.packet()+3)%3],X+9+I*(Width-12)/3,Actions,(Width-30)/3,45);
 }else if(Event.kind==Echo::Kind::Pressure){
  for(int I=0;I<3;I++){
   FString Choice=FString::Printf(TEXT("%d → %d"),101,G.reading(I));
   Button(40+I,Choice,X+9+I*(Width-12)/3,Actions,(Width-30)/3,45);
  }
 }else if(Event.kind==Echo::Kind::Choice){
  Button(0,Str(Event.left),X+9,Actions,Width*.5f-12,45,true,false);
  Button(1,Str(Event.right),X+Width*.5f+3,Actions,Width*.5f-12,45);
 }else{
  Button(Event.kind==Echo::Kind::Circuit?2:0,Str(Event.left),X+9,Actions,Width-18,45,true);
 }
 FString Info=FString::Printf(TEXT("%.0f / %.0f Дж    +%.1f/с"),S.energy,G.cap(),G.output());
 FString Status=FString::Printf(TEXT("Нагрев %.0f%%    ·    Цена %d Дж"),S.heat,G.cost());
 if(G.hint>0){
  const TCHAR* Messages[]={TEXT(""),TEXT("Сдвинь метку в зелёную зону"),TEXT("Остываю. Дай пару секунд"),TEXT("Контакт пойман"),TEXT("Цепь набирает заряд"),TEXT("Не хватает топлива"),TEXT("Добавь заряд кнопкой +"),TEXT("Это кабина: давление ровное"),TEXT("Это бак: давление растёт"),TEXT("Батарея уже полная"),TEXT("Номер уже был принят"),TEXT("Пакет старше сеанса")};
  Status=Messages[G.feedback];
 }
 if(End){Info=TEXT("Канал открыт");Status=TEXT("Полёт завершён");}
 if(S.index==Echo::Fall)Status=TEXT("Кнопка + подключает кассету");
 if(S.index==0){Info=TEXT("Аварийный режим");Status=TEXT("Доступна одна кассета");}
 if(S.index>0&&!End&&!S.queued&&Event.kind!=Echo::Kind::Circuit)Box(X,Foot+53,(Width-165)*S.energy/G.cap(),2,Mint);
 Label(Info,X,Foot+6,19,Paper,Width-165);
 Label(Status,X,Foot+34,14,G.hint>0?Gold:Grey,Width-160);
 if(S.index!=0&&!End&&!S.queued&&Event.kind!=Echo::Kind::Circuit)Button(2,G.pulse>0?FString::Printf(TEXT("+%.0f"),G.added):FString(TEXT("+")),X+Width-154,Foot,58,58,true);
 Button(7,TEXT("Системы"),X+Width-89,Foot,89,58);
}
void AFlightHUD::Overlay(){
 const auto& G=Pilot->G;const auto& S=G.s;
 float Width=FMath::Min(W-40.f,500.f),X=(W-Width)/2,Y=Top+80;
 Box(0,0,W,H,FLinearColor(.003,.009,.016,.96));
 Label(Pilot->Panel==1?TEXT("Настройки"):Pilot->Panel==2?TEXT("Журнал"):TEXT("Системы"),X,Top,30,Paper,Width-55);
 Button(9,TEXT("×"),X+Width-46,Top,46,46);
 if(Pilot->Panel==1){
  Label(TEXT("ГРАФИКА"),X,Y,14,Mint);Y+=30;
  const TCHAR* Presets[]={TEXT("Эко"),TEXT("Баланс"),TEXT("Высоко"),TEXT("Ультра")};
  for(int I=0;I<4;I++)Button(10+I,Presets[I],X+I*(Width+4)/4,Y,(Width-12)/4,48,S.quality==I);
  Y+=67;
  Button(14,TEXT("Тени станции   ·   ")+Toggle(S.shadows),X,Y,Width,48);Y+=56;
  Button(15,TEXT("Лучи сквозь пыль   ·   ")+Toggle(S.rays),X,Y,Width,48);Y+=56;
  Button(16,FString::Printf(TEXT("Лимит кадров   ·   %d FPS"),S.fps),X,Y,Width,48);Y+=56;
  Button(17,TEXT("Автомасштаб   ·   ")+Toggle(S.automatic),X,Y,Width,48);Y+=70;
  Paragraph(TEXT("Автомасштаб снижает разрешение при долгих просадках и возвращает его, когда нагрузка падает. Лучи рассчитывают тень пыли на поверхности Земли."),X,Y,Width,16,Grey);
  Button(23,Pilot->Confirm>0?TEXT("Стереть прогресс и начать?"):TEXT("Начать заново"),X,Bottom-117,Width,46);
 }else if(Pilot->Panel==2){
  int J=Pilot->LogIndex;const auto& E=Echo::Story[J];
  Label(FString::Printf(TEXT("%02d   /   %02d     ·     %s"),J+1,S.index+1,*Str(E.voice)),X,Y,15,Mint,Width);
  Label(Str(E.title),X,Y+40,26,Paper,Width);
  float Used=Paragraph(Narrative(J),X,Y+91,Width,19,Paper);
  if(J<S.index&&E.kind==Echo::Kind::Choice){
   bool Right=J==Echo::FinalOrbit?G.has(Echo::High):J==Echo::Tables?G.has(Echo::Shared):J==Echo::Mirror?G.has(Echo::Tower):!G.has(E.a);
   Paragraph(TEXT("Решение: ")+Str(Right?E.right:E.left),X,Y+110+Used,Width,17,Gold);
  }
  Button(21,TEXT("Ранее"),X,Bottom-119,Width*.5-4,48,false,J==0);
  Button(22,TEXT("Далее"),X+Width*.5+4,Bottom-119,Width*.5-4,48,false,J>=S.index);
 }else{
  Label(TEXT("ПРИОРИТЕТ ПИТАНИЯ"),X,Y,14,Mint);Y+=30;
  const TCHAR* Names[]={TEXT("Баланс"),TEXT("Заряд"),TEXT("Охлаждение")};
  for(int I=0;I<3;I++)Button(30+I,Names[I],X+(Width+5)*I/3,Y,(Width-10)/3,47,S.priority==I);
  Y+=70;
  Y+=Paragraph(TEXT("Заряд быстрее наполняет батарею, но замедляет охлаждение. Охлаждение помогает при частых импульсах. В тени солнечные панели не работают."),X,Y,Width,17,Grey)+24;
  FString Lines[]={FString::Printf(TEXT("Солнечная мощность     %.2f Вт"),G.solar()),FString::Printf(TEXT("Отвод тепла     %.1f %%/с"),G.cool()),FString::Printf(TEXT("Топливо     %.1f кг"),S.fuel),FString::Printf(TEXT("Период     %.1f мин"),G.period()/60),FString::Printf(TEXT("Суммарный импульс     %.1f м/с"),S.dv)};
  for(auto& Line:Lines){Box(X,Y,Width,1,Dim);Label(Line,X,Y+11,17,Paper,Width);Y+=44;}
 }
 Button(9,TEXT("Вернуться"),X,Bottom-54,Width,54,true);
}
