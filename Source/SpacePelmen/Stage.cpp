#include "Pelmen.h"
#include "ProceduralMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Engine/DirectionalLight.h"
#include "Engine/PointLight.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/World.h"

namespace SceneArt {
constexpr double Radius=9800;
const FVector Sun=FVector(-.48,.8,.36).GetSafeNormal();
const FLinearColor White(.77,.8,.75), Ink(.025,.038,.057), Copper(.84,.34,.086), Steel(.25,.32,.38), Cyan(.18,.84,1.);
struct Mesh {
 TArray<FVector> P,N;
 TArray<int32> I;
 TArray<FVector2D> UV;
 TArray<FLinearColor> C;
 TArray<FProcMeshTangent> T;
 void Point(FVector Pos,FVector Normal,FVector2D Tex,FLinearColor Color){
  P.Add(Pos);N.Add(Normal);UV.Add(Tex);C.Add(Color);
 }
 void Quad(FVector A,FVector B,FVector D,FVector E,FLinearColor Col){
  FVector Normal=FVector::CrossProduct(B-A,D-A).GetSafeNormal();
  int32 K=P.Num();
  Point(A,Normal,{0,0},Col);Point(B,Normal,{1,0},Col);Point(D,Normal,{1,1},Col);Point(E,Normal,{0,1},Col);
  I.Append({K,K+2,K+1,K,K+3,K+2});
 }
 void Block(FVector At,FVector Ext,FLinearColor Col){
  FVector X(Ext.X,0,0),Y(0,Ext.Y,0),Z(0,0,Ext.Z);
  auto Face=[&](FVector A,FVector B,FVector D){Quad(At+A-B-D,At+A+B-D,At+A+B+D,At+A-B+D,Col);};
  Face(X,Y,Z);Face(-X,Z,Y);Face(Y,Z,X);Face(-Y,X,Z);Face(Z,X,Y);Face(-Z,Y,X);
 }
 void Barrel(FVector At,double L,double R,FLinearColor Col,int32 Steps=32){
  int32 K=P.Num();
  for(int32 J=0;J<=Steps;J++){
   double A=Echo::Pi2*J/Steps;
   FVector D(std::cos(A),0,std::sin(A));
   for(int32 B=0;B<2;B++)Point(At+D*R+FVector(0,B?L:-L,0),D,{double(J)/Steps,double(B)},Col);
   if(J<Steps){int32 M=K+2*J;I.Append({M,M+2,M+1,M+1,M+2,M+3});}
  }
  for(int32 S:{-1,1}){
   FVector Axis(0,S,0),End=At+Axis*L;int32 M=P.Num();
   Point(End,Axis,{.5,.5},Col);
   for(int32 J=0;J<=Steps;J++){
    double A=Echo::Pi2*J/Steps;
    Point(End+FVector(std::cos(A)*R,0,std::sin(A)*R),Axis,{0,0},Col);
    if(J<Steps)I.Append({M,M+J+(S>0?1:2),M+J+(S>0?2:1)});
   }
  }
 }
 void Pelmen(){
  const FLinearColor Flour(.94,.73,.43);
  auto Shape=[](double A,double V){
   double X=22*std::cos(V)*std::cos(A),Z=16*std::cos(V)*std::sin(A);
   double H=std::sin(V);
   X*=1.-.15*FMath::SmoothStep(3.84,16.,Z);
   double Crease=std::exp(-FMath::Square(X/7.36)-FMath::Square((Z-7.68)/4.8));
   return FVector(-9.5*H-std::max(H,0.)*(1.4*std::exp(-FMath::Square((Z+3.2)/10.24))-2.88*Crease),X,Z);
  };
  for(int J=0;J<=36;J++){
   double V=(J/36.-.5)*UE_PI;
   for(int K=0;K<=80;K++){
    double A=K*Echo::Pi2/80;
    FVector Pos=Shape(A,V);
    FVector Normal=FVector::CrossProduct(Shape(A+.0001,V)-Shape(A-.0001,V),Shape(A,V+.0001)-Shape(A,V-.0001)).GetSafeNormal();
    if(J==0||J==36)Normal=FVector(J==0?1:-1,0,0);
    if(FVector::DotProduct(Pos,Normal)<0)Normal=-Normal;
    Point(Pos,Normal,{K/80.,J/36.},Flour);
    int M=J*81+K;
    if(K<80&&J<36){if(J>0)I.Append({M,M+1,M+81});if(J<35)I.Append({M+1,M+82,M+81});}
   }
  }
  int Start=P.Num();
  for(int J=0;J<=132;J++){
   double A=J*Echo::Pi2/132;
   for(int K=0;K<=10;K++){
    double B=K*Echo::Pi2/10;
    FVector Norm(-std::sin(B),std::cos(B)*std::cos(A),std::cos(B)*std::sin(A));
    Point(Shape(A,0)+Norm*(1.17+.28*std::cos(A*22)),Norm,{J/132.,K/10.},Flour);
    int M=Start+J*11+K;
    if(J<132&&K<10)I.Append({M,M+1,M+11,M+1,M+12,M+11});
   }
  }
  Block({3,0,-18},{10,25,1.3},Steel);
  for(int K:{-1,1})Block({0,22.*K,-6},{8,1,12},K<0?Copper:White);
 }
 void Sphere(int32 Steps,double R,bool Inside){
  int32 Rows=Steps/2;
  for(int32 J=0;J<=Rows;J++){
   double V=double(J)/Rows,B=(.5-V)*UE_PI;
   for(int32 L=0;L<=Steps;L++){
    double U=double(L)/Steps,A=(U-.5)*Echo::Pi2;
    FVector D(-std::cos(A)*std::cos(B),std::sin(A)*std::cos(B),std::sin(B));
    Point(R*D,Inside?-D:D,{U,V},FLinearColor::White);
    if(J<Rows&&L<Steps){
     int32 K=J*(Steps+1)+L,M=K+Steps+1;
     if(Inside)I.Append({K,K+1,M,M,K+1,M+1});
     else I.Append({K,M,K+1,M,M+1,K+1});
    }
   }
  }
 }
 void Put(UProceduralMeshComponent* Obj,int32 Section,const TCHAR* Name){
  Obj->CreateMeshSection_LinearColor(Section,P,I,N,UV,TArray<FVector2D>(),TArray<FVector2D>(),TArray<FVector2D>(),C,T,false,false);
  FString Path=FString::Printf(TEXT("/Game/Flight/%s.%s"),Name,Name);
  if(auto* Mat=LoadObject<UMaterialInterface>(nullptr,*Path))Obj->SetMaterial(Section,Mat);
 }
};
}
using namespace SceneArt;

AFlightStage::AFlightStage(){
 SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Origin")));
 auto Make=[&](const TCHAR* Name){
  auto* Obj=CreateDefaultSubobject<UProceduralMeshComponent>(Name);
  Obj->SetupAttachment(GetRootComponent());Obj->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  Obj->SetCanEverAffectNavigation(false);return Obj;
 };
 Globe=Make(TEXT("Earth"));Sky=Make(TEXT("Sky"));Ship=Make(TEXT("Station"));Probe=Make(TEXT("Scout"));Cassette=Make(TEXT("Cell"));
 Globe->SetCastShadow(false);Sky->SetCastShadow(false);
}
void AFlightStage::Setup(){
 Camera=GetWorld()->SpawnActor<ACameraActor>();
 UCameraComponent* Lens=Camera->GetCameraComponent();
 Lens->bConstrainAspectRatio=false;
 Lens->bOverrideAspectRatioAxisConstraint=true;
 Lens->AspectRatioAxisConstraint=AspectRatio_MaintainYFOV;
 Lens->SetAspectRatio(1.f);Lens->SetFieldOfView(55);
 auto& Post=Lens->PostProcessSettings;
 Post.bOverride_AutoExposureMethod=true;Post.AutoExposureMethod=AEM_Manual;
 Post.bOverride_AutoExposureApplyPhysicalCameraExposure=true;Post.AutoExposureApplyPhysicalCameraExposure=false;
 Post.bOverride_AutoExposureBias=true;Post.AutoExposureBias=0;
 Post.bOverride_BloomIntensity=true;Post.BloomIntensity=.42f;
 Post.bOverride_VignetteIntensity=true;Post.VignetteIntensity=.24f;
 Key=GetWorld()->SpawnActor<ADirectionalLight>();
 auto* Dir=CastChecked<UDirectionalLightComponent>(Key->GetLightComponent());
 Dir->SetMobility(EComponentMobility::Movable);Dir->SetLightColor(FLinearColor(1,.84,.69));
 Dir->SetDynamicShadowDistanceMovableLight(700);Dir->SetDynamicShadowCascades(2);
 Key->SetActorRotation((-Sun).Rotation());
 Bounce=GetWorld()->SpawnActor<APointLight>();
 auto* Fill=CastChecked<UPointLightComponent>(Bounce->GetLightComponent());
 Fill->SetMobility(EComponentMobility::Movable);Fill->SetCastShadows(false);Fill->SetAttenuationRadius(480);
 Fill->SetLightColor(FLinearColor(.53,.73,1.));Fill->SetIntensity(13);
 Mesh Stars;Stars.Sphere(96,180000,true);Stars.Put(Sky,0,TEXT("Sky"));
 Space=Sky->CreateDynamicMaterialInstance(0);
 if(Space)Space->SetVectorParameterValue(TEXT("Sol"),FLinearColor(Sun.X,Sun.Y,Sun.Z,1));
 Mesh Meal;Meal.Pelmen();Meal.Put(Cassette,0,TEXT("Hull"));Cassette->SetVisibility(false);
 Mesh Drone;Drone.Barrel(FVector::ZeroVector,5,4,White,12);
 Drone.Block({0,0,0},{.4,15,2},Steel);Drone.Block({-4,0,0},{1,1,1},Cyan);
 Drone.Put(Probe,0,TEXT("Hull"));Probe->SetVisibility(false);
}
void AFlightStage::Graphics(const Echo::State& S){
 if(Detail!=S.quality){
  Detail=S.quality;int Steps[]={96,144,208,288};
  Mesh Planet;Planet.Sphere(Steps[Detail],Radius,false);Planet.Put(Globe,0,TEXT("Planet"));
  Ground=Globe->CreateDynamicMaterialInstance(0);
  if(Ground)Ground->SetScalarParameterValue(TEXT("Quality"),Detail);
  if(Space)Space->SetScalarParameterValue(TEXT("Quality"),Detail);
  Parts=-1;
 }
 if(Ground)Ground->SetScalarParameterValue(TEXT("Rays"),S.rays?1:0);
 Key->GetLightComponent()->SetCastShadows(S.shadows);
 Ship->SetCastShadow(S.shadows);
 Camera->GetCameraComponent()->PostProcessSettings.BloomIntensity=Detail==0?0.f:.21f+.09f*Detail;
}
void AFlightStage::BuildShip(int32 Flags){
 Parts=Flags;
 Mesh Body,Fittings,Panels,Lamps;
 Body.Barrel({0,0,0},39,15.5,White);
 Body.Barrel({0,0,-15},17,8,Steel);
 Fittings.Barrel({0,0,0},68,1.65,Steel,12);
 for(int Side:{-1,1}){
  double S=Side;
  Fittings.Barrel({0,38*S,0},3,16.3,Ink);
  Fittings.Barrel({0,41*S,0},1.6,14,Steel);
  Fittings.Barrel({0,43*S,0},1,10.5,Copper);
  for(double Y:{12.,32.}) Fittings.Barrel({0,Y*S,0},.68,15.94,Steel);
  Fittings.Barrel({0,S*15,-15},1.3,8.5,Ink,20);
  Fittings.Barrel({0,S*51,0},3,3.8,Copper,16);
  double Y=62*S;
  double Tall=(Flags&Echo::Array)?43.:34.;
  Panels.Block({0,Y,0},{.65,10.6,Tall},Ink);
  for(int K:{-1,1}){
   Fittings.Block({0,Y+K*10.8,0},{1,.44,Tall+.55},White);
   Fittings.Block({0,Y,K*Tall},{1,11.1,.48},Steel);
  }
  int Rows=Detail==0?6:14, Cols=Detail==0?2:4;
  for(int R=0;R<Rows;R++)for(int Col=0;Col<Cols;Col++){
   double Z=-Tall+(R+.5)*2*Tall/Rows;
   double U=Y-10.45+(Col+.5)*20.9/Cols;
   double Tone=1.+.11*std::cos(R*3+Col*17);
   Panels.Block({.0,U,Z},{.72,10.45/Cols-.085,Tall/Rows-.145},FLinearColor(.018*Tone,.082*Tone,.22*Tone));
  }
  Fittings.Block({0,Y,0},{.94,.28,Tall},Copper);
  if(Detail>0)for(int J=0;J<10;J++){
   double A=J*Echo::Pi2/10;
   Fittings.Block({16.2*std::cos(A),S*37.,16.2*std::sin(A)},{.46,.72,.46},White);
  }
 }
 for(int K:{-1,1}){
  Fittings.Block({K*15.3,-17,1.2},{1.4,9,4.2},Ink);
  for(int J=0;J<3;J++)Lamps.Block({K*16.8,-22.+J*5,1.2},{.2,1.65,2.4},Cyan);
  Lamps.Block({K*15.72,20,1},{.45,3,.56},FLinearColor(1,.54,.12));
  Fittings.Block({K*14.8,2,-4},{.6,7,1.3},Copper);
 }
 Fittings.Block({0,5,19},{.9,.9,5},Steel);
 Fittings.Barrel({0,5,24},1.1,5.3,White,20);
 Lamps.Block({0,5,30},{.6,.6,.6},Cyan);
 if(Flags&Echo::Cell)Body.Block({0,-6,-23},{7,11,3.2},White);
 if(Flags&Echo::Antenna)for(int J:{-1,1})Fittings.Block({0,12.+J*7,23},{.7,.7,9},Copper);
 if(Flags&Echo::Relay)Fittings.Block({0,-25,19},{1,6,6},Steel);
 if(Flags&Echo::Safe)Lamps.Barrel({0,29,0},.42,15.9,Cyan);
 if(Flags&(1<<22)){
  for(int I=0;I<8;I++)Fittings.Block({0,-6.+I*1.6,-25},{3,.42,3.8},Steel);
 }
 if(Flags&Echo::Tug){
  Body.Barrel({0,22,-16},8,5,White,18);
  Fittings.Barrel({0,31,-16},1.7,4.7,Copper,18);
 }
 if(Flags&Echo::FrameKept){
  Fittings.Block({0,-24,-21},{.72,10,7},Steel);
  Body.Block({-.9,-24,-21},{.18,9.4,6.45},White);
 }
 Body.Put(Ship,0,TEXT("Hull"));Fittings.Put(Ship,1,TEXT("Alloy"));Panels.Put(Ship,2,TEXT("Silicon"));Lamps.Put(Ship,3,TEXT("Lamp"));
}
void AFlightStage::Update(const Echo::Game& G,float Dt,float Aspect,float Focus){
 const auto& S=G.s;
 int32 Visual=int32(S.flags)|(S.index>Echo::Radiator?1<<22:0);
 if(Parts!=Visual)BuildShip(Visual);
 auto P=G.position();
 FVector Pos=FVector(P.x,P.y,P.z)*(Radius*1.14/Echo::Earth);
 FQuat Frame=FRotationMatrix::MakeFromXZ(Sun,FVector::UpVector).ToQuat();
 Ship->SetWorldLocationAndRotation(Pos,Frame);
 Ship->SetVisibility(S.index!=1);
 double Yaw=99.+S.elapsed*360./86164.;
 FQuat Spin=FRotator(0,Yaw,0).Quaternion();Globe->SetWorldRotation(Spin);
 FVector Local=Spin.UnrotateVector(Sun);
 if(Ground){
  Ground->SetVectorParameterValue(TEXT("Sol"),FLinearColor(Local.X,Local.Y,Local.Z,1));
  Ground->SetScalarParameterValue(TEXT("Clock"),float(S.elapsed));
 }
 Key->GetLightComponent()->SetIntensity(float(4.2*G.light()));
 Bounce->SetActorLocation(Pos-Sun*103+FVector(0,0,60));
 Bounce->GetLightComponent()->SetIntensity(9.f+float(G.light())*16.f);
 Blend=FMath::Clamp(Blend+(S.nearView?1.f:-1.f)*Dt/1.35f,0.f,1.f);
 double B=Blend*Blend*(3.-2.*Blend);
 Scale=FMath::FInterpTo(Scale,float(S.zoom),Dt,8.f);
 double Tan=std::tan(55.*UE_PI/360.),TX=Tan*Aspect;
 double Frac=std::min(.255*Aspect,.126)*std::min(1.11f,Scale);
 double Far=Radius*std::sqrt(1.+1./std::pow(2.*Frac*Tan,2));
 FVector Wide(-Far,0,Far*Tan*(2*Focus-1));
 FVector A=Pos-Wide;
 double WideX=A.Y/A.X,WideZ=A.Z/A.X;
 FVector R=Frame.GetRightVector(),U=Frame.GetUpVector();
 FVector Back=-(Sun-R*(TX*.38)-U*.155).GetSafeNormal();
 double D=74./(std::min(TX*.68,Tan*.34)*Scale);
 double Along=FVector::DotProduct(Pos,Back),Det=Along*Along-Pos.SizeSquared()+FMath::Square(Radius*1.018);
 if(Along<0&&Det>0)D=std::min(D,.90*(-Along-std::sqrt(Det)));
 FVector Close=Pos+Back*D;
 FVector Path=FQuat::Slerp(FQuat::Identity,FQuat::FindBetweenNormals(Wide.GetSafeNormal(),Close.GetSafeNormal()),B).RotateVector(Wide.GetSafeNormal());
 double Len=std::exp((1-B)*std::log(Wide.Size())+B*std::log(Close.Size()));
 FVector Eye=Path*Len;
 FQuat Ref=FQuat::Slerp(FQuat::Identity,FRotationMatrix::MakeFromXZ(-Back,FVector::UpVector).ToQuat(),B);
 FVector Ray=FVector(1,WideX*(1-B),WideZ*(1-B)+B*Tan*(1.-2.*(Focus+.035))).GetSafeNormal();
 FQuat Look=Ref*FQuat::FindBetweenNormals(Ray,Ref.UnrotateVector((Pos-Eye).GetSafeNormal()));
 Camera->SetActorLocationAndRotation(Eye,Look);
 Cassette->SetVisibility(S.index==1);
 if(S.index==1){
  double Range=24./std::min(TX*.45,Tan*.215);
  FVector Centre=Eye+Look.RotateVector(FVector(Range,0,Range*Tan*(1.-2.*Focus)));
  Cassette->SetWorldLocationAndRotation(Centre,Look*FRotator(-12,10*std::sin(S.sweep*2.35),-5).Quaternion());
  Bounce->SetActorLocation(Centre+Look.RotateVector(FVector(-66,34,32)));
  Bounce->GetLightComponent()->SetIntensity(42);
 }
 Sky->SetWorldLocation(Eye);
 if(Launch>0){
  Launch=FMath::Max(0.f,Launch-Dt);
  float V=1.f-Launch/5.f;
  Probe->SetWorldLocationAndRotation(Pos+Frame.RotateVector(FVector(-40-V*480,85+V*520,-12-V*V*790)),Frame);
  Probe->SetVisibility(Launch>0);
 }else Probe->SetVisibility(false);
}
