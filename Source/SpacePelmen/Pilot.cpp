#include "Pelmen.h"
#include "Camera/CameraActor.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Engine/GameViewportClient.h"
#include "Kismet/GameplayStatics.h"
#include "HAL/IConsoleManager.h"
#include "Misc/CoreDelegates.h"
#include "Misc/Crc.h"
#include "Modules/ModuleManager.h"
#include "Serialization/MemoryReader.h"
#include "Serialization/MemoryWriter.h"
#include "InputCoreTypes.h"

IMPLEMENT_PRIMARY_GAME_MODULE(FDefaultGameModuleImpl,SpacePelmen,"SpacePelmen");

namespace FlightIO {
void Pack(FArchive& Ar,Echo::State& S){
 uint32 Schema=0x53503032;
 Ar<<Schema;
 if(Schema!=0x53503032){Ar.SetError();return;}
 Ar<<S.index<<S.quality<<S.fps<<S.priority<<S.cargo<<S.flags;
 Ar<<S.phase<<S.energy<<S.heat<<S.peri<<S.fuel<<S.dv<<S.elapsed<<S.lock<<S.sweep<<S.tuned<<S.until;
 Ar<<S.queued<<S.nearView<<S.shadows<<S.rays<<S.automatic<<S.zoom;
}
void Set(const TCHAR* Name,float Value){
 if(IConsoleVariable* V=IConsoleManager::Get().FindConsoleVariable(Name))V->Set(Value,ECVF_SetByCode);
}
void Resolution(float V){
 Set(TEXT("r.ScreenPercentage"),V);
 Set(TEXT("r.MobileContentScaleFactor"),V>=99.9f?0.f:V*.018f);
}
}
APelmenMode::APelmenMode(){
 DefaultPawnClass=nullptr;
 PlayerControllerClass=AFlightPilot::StaticClass();
 HUDClass=AFlightHUD::StaticClass();
}
void AFlightPilot::Load(){
 for(const auto* Slot:{TEXT("SignalA"),TEXT("SignalB")}){
  auto* Data=Cast<UPelmenSave>(UGameplayStatics::LoadGameFromSlot(Slot,0));
  if(!Data||Data->Generation<=Generation||Data->Bytes.IsEmpty()||Data->Bytes.Num()>512)continue;
  if(FCrc::MemCrc32(Data->Bytes.GetData(),Data->Bytes.Num())!=Data->Checksum)continue;
  FMemoryReader Reader(Data->Bytes,true);Echo::Game Candidate;
  FlightIO::Pack(Reader,Candidate.s);
  if(!Reader.IsError()&&Reader.AtEnd()&&Candidate.validate()){G.s=Candidate.s;Generation=Data->Generation;}
 }
}
void AFlightPilot::Store(){
 if(!G.validate())return;
 auto* Data=NewObject<UPelmenSave>();
 FMemoryWriter Writer(Data->Bytes,true);FlightIO::Pack(Writer,G.s);
 Data->Checksum=FCrc::MemCrc32(Data->Bytes.GetData(),Data->Bytes.Num());
 Data->Generation=Generation+1;
 if(UGameplayStatics::SaveGameToSlot(Data,Generation%2?TEXT("SignalB"):TEXT("SignalA"),0))Generation++;
 SaveIn=18;
}
void AFlightPilot::BeginPlay(){
 Super::BeginPlay();
 if(!IsLocalController())return;
 bAutoManageActiveCameraTarget=false;
 bShowMouseCursor=!PLATFORM_ANDROID;
 SetInputMode(FInputModeGameAndUI().SetHideCursorDuringCapture(false).SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock));
 Load();
 Stage=GetWorld()->SpawnActor<AFlightStage>();
 Stage->Setup();ApplyGraphics();
 Stage->Blend=G.s.nearView?1:0;Stage->Scale=float(G.s.zoom);
 SetViewTarget(Stage->Camera);
 BackgroundHandle=FCoreDelegates::ApplicationWillEnterBackgroundDelegate.AddUObject(this,&AFlightPilot::Store);
 SaveIn=18;
}
void AFlightPilot::EndPlay(const EEndPlayReason::Type Reason){
 FCoreDelegates::ApplicationWillEnterBackgroundDelegate.Remove(BackgroundHandle);
 if(Stage)Store();
 Super::EndPlay(Reason);
}
void AFlightPilot::ApplyGraphics(){
 auto& S=G.s;
 static const float Scales[]={65,77,90,100};
 AdaptiveScale=Scales[S.quality];
 FlightIO::Resolution(AdaptiveScale);
 FlightIO::Set(TEXT("r.ShadowQuality"),S.shadows?float(S.quality+2):0);
 FlightIO::Set(TEXT("r.Shadow.MaxResolution"),float(512<<FMath::Min(2,S.quality)));
 FlightIO::Set(TEXT("r.BloomQuality"),float(S.quality+1));
 FlightIO::Set(TEXT("r.MaxAnisotropy"),float(2<<S.quality));
 FlightIO::Set(TEXT("t.MaxFPS"),float(S.fps));
 Stage->Graphics(S);
 AdaptTime=0;
}
void AFlightPilot::Slide(float X){
 for(const auto& Button:Buttons)if(Button.Id==8){
  G.s.tuned=FMath::Clamp((double(X)-Button.Rect.Min.X)/Button.Rect.GetSize().X,0.,1.);break;
 }
}
void AFlightPilot::InputFrame(){
 float X=0,Y=0,X2=0,Y2=0;bool Down=false,Other=false;
 GetInputTouchState(ETouchIndex::Touch1,X,Y,Down);
 GetInputTouchState(ETouchIndex::Touch2,X2,Y2,Other);
 if(!Down&&!Other&&IsInputKeyDown(EKeys::LeftMouseButton))Down=GetMousePosition(X,Y);
 if(WasInputKeyJustPressed(EKeys::Escape)||WasInputKeyJustPressed(EKeys::Android_Back)){Do(Panel?9:5);return;}
 FVector2D At(X,Y);
 if(Down&&Other&&Panel==0){
  float Dist=float(FVector2D::Distance(At,FVector2D(X2,Y2)));
  if(Pinch>8)G.s.zoom=FMath::Clamp(G.s.zoom*Dist/Pinch,.75,1.35);
  Pinch=Dist;Multi=true;Pressed=false;Capture=-1;return;
 }
 Pinch=0;
 if(Multi){if(!Down&&!Other)Multi=false;return;}
 if(Down&&!Pressed){
  Pressed=true;DragStart=At;Capture=-1;
  for(const auto& B:Buttons)if(B.Rect.IsInsideOrOn(At)){Capture=B.Id;break;}
  if(Capture==2)Do(2);
 }
 if(Down&&Capture==8)Slide(X);
 if(Down&&Capture>=0&&Capture!=8){
  bool Inside=false;for(const auto& B:Buttons)if(B.Id==Capture&&B.Rect.IsInsideOrOn(At))Inside=true;
  if(!Inside)Capture=-1;
 }
 if(!Down&&Pressed){
  int32 Id=Capture;Capture=-1;Pressed=false;
  if(Id>=0&&Id!=8&&Id!=2)Do(Id);
 }
}
void AFlightPilot::ResetRun(){
 auto Old=G.s;
 G=Echo::Game{};G.s.quality=Old.quality;G.s.shadows=Old.shadows;G.s.rays=Old.rays;G.s.fps=Old.fps;G.s.automatic=Old.automatic;
 Stage->Launch=0;Panel=0;Confirm=0;Store();
}
void AFlightPilot::Do(int32 Id){
 int32 Previous=G.s.index;
 bool WasQueued=G.s.queued;
 if(Id==5){Panel=1;return;}
 if(Id==9){Panel=0;Confirm=0;Store();return;}
 if(Id==6){Panel=2;LogIndex=G.s.index;return;}
 if(Id==7){Panel=3;return;}
 if(Id==21){LogIndex=FMath::Max(0,LogIndex-1);return;}
 if(Id==22){LogIndex=FMath::Min(G.s.index,LogIndex+1);return;}
 if(Id==23){if(Confirm>0)ResetRun();else Confirm=4;return;}
 if(Panel==1){
  if(Id>=10&&Id<=13){G.s.quality=Id-10;G.s.shadows=Id>=11;G.s.rays=Id>=12;}
  else if(Id==14)G.s.shadows=!G.s.shadows;
  else if(Id==15)G.s.rays=!G.s.rays;
  else if(Id==16)G.s.fps=G.s.fps==30?60:G.s.fps==60?90:30;
  else if(Id==17)G.s.automatic=!G.s.automatic;
  else return;
  ApplyGraphics();Store();return;
 }
 if(Panel==3&&Id>=30&&Id<=32){G.s.priority=Id-30;Panel=0;Store();return;}
 if(Panel)return;
 if(Id==3||Id==4){G.s.nearView=Id==4;return;}
 if(Id==2)G.tap();
 if(Id>=40&&Id<=42)G.measure(Id-40);
 if(Id>=50&&Id<=52)G.selectPacket(Id-50);
 if(Id==0||Id==1)G.act(Id);
 if(Previous!=G.s.index||(G.s.queued&&!WasQueued)){
  if(Previous==Echo::BuildScout){Stage->Launch=5;}

  Store();
 }
}
void AFlightPilot::PlayerTick(float DeltaSeconds){
 Super::PlayerTick(DeltaSeconds);
 if(!Stage)return;
 int32 SX=0,SY=0;GetViewportSize(SX,SY);if(SX<1||SY<1)return;
 float Dt=FMath::Min(DeltaSeconds,.10f);
 Confirm=FMath::Max(0.f,Confirm-Dt);
 InputFrame();
 int32 Previous=G.s.index;
 if(!Panel)G.tick(Dt);
 if(G.s.index!=Previous&&(Previous==Echo::Horizon||Previous==Echo::Capsule))Stage->Launch=5;
 SaveIn-=Dt;
 if(Previous!=G.s.index||SaveIn<=0)Store();
 float Aspect=float(SX)/SY;
 Stage->Update(G,Panel?0:Dt,Aspect,Aspect>.55f?.297f:.317f);
 if(G.s.automatic&&!Panel){
  FrameAverage=FMath::Lerp(FrameAverage,Dt,.04f);
  AdaptTime+=Dt;
  if(AdaptTime>4.f){
   float MaxScale[]={65,77,90,100};
   float Load=FrameAverage*G.s.fps;
   float Next=FMath::Clamp(AdaptiveScale+(Load>1.17f?-6.f:Load<1.035f?3.f:0.f),55.f,MaxScale[G.s.quality]);
   if(Next!=AdaptiveScale){AdaptiveScale=Next;FlightIO::Resolution(Next);}
   AdaptTime=0;
  }
 }
}
