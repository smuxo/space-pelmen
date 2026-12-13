#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/HUD.h"
#include "GameFramework/SaveGame.h"
#include "Flight.h"
#include "Pelmen.generated.h"

class UProceduralMeshComponent;
class UMaterialInstanceDynamic;
class ACameraActor;
class ADirectionalLight;
class APointLight;

UCLASS()
class UPelmenSave : public USaveGame
{
 GENERATED_BODY()
public:
 UPROPERTY(SaveGame) TArray<uint8> Bytes;
 UPROPERTY(SaveGame) uint32 Checksum=0;
 UPROPERTY(SaveGame) int32 Generation=0;
};

UCLASS()
class APelmenMode : public AGameModeBase
{
 GENERATED_BODY()
public:
 APelmenMode();
};

UCLASS()
class AFlightStage : public AActor
{
 GENERATED_BODY()
public:
 AFlightStage();
 UPROPERTY() TObjectPtr<UProceduralMeshComponent> Globe;
 UPROPERTY() TObjectPtr<UProceduralMeshComponent> Sky;
 UPROPERTY() TObjectPtr<UProceduralMeshComponent> Ship;
 UPROPERTY() TObjectPtr<UProceduralMeshComponent> Probe;
 UPROPERTY() TObjectPtr<UProceduralMeshComponent> Cassette;
 UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> Ground;
 UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> Space;
 UPROPERTY() TObjectPtr<ACameraActor> Camera;
 UPROPERTY() TObjectPtr<ADirectionalLight> Key;
 UPROPERTY() TObjectPtr<APointLight> Bounce;
 int32 Detail=-1, Parts=-1;
 float Blend=0, Scale=1, Launch=0;
 void Setup();
 void Update(const Echo::Game& G,float Dt,float Aspect,float Focus);
 void BuildShip(int32 Flags);
 void Graphics(const Echo::State& S);
};

struct FOrbButton
{
 int32 Id;
 FBox2D Rect;
};

UCLASS()
class AFlightPilot : public APlayerController
{
 GENERATED_BODY()
public:
 Echo::Game G;
 UPROPERTY() TObjectPtr<AFlightStage> Stage;
 TArray<FOrbButton> Buttons;
 FVector2D DragStart=FVector2D::ZeroVector;
 float Pinch=0, SaveIn=0, FrameAverage=.016f, AdaptTime=0, AdaptiveScale=1, Confirm=0;
 bool Pressed=false, Multi=false;
 int32 Panel=0, Capture=-1, Generation=0, LogIndex=0;
 FDelegateHandle BackgroundHandle;
 virtual void BeginPlay() override;
 virtual void PlayerTick(float DeltaSeconds) override;
 virtual void EndPlay(const EEndPlayReason::Type Reason) override;
 void Store();
 void Load();
 void ApplyGraphics();
 void InputFrame();
 void Do(int32 Id);
 void Slide(float X);
 void ResetRun();
};

UCLASS()
class AFlightHUD : public AHUD
{
 GENERATED_BODY()
public:
 virtual void DrawHUD() override;
private:
 AFlightPilot* Pilot=nullptr;
 float Unit=1,W=0,H=0,Top=0,Bottom=0;
 void Box(float X,float Y,float Width,float Height,FLinearColor C);
 void Label(const FString& S,float X,float Y,float Size,FLinearColor C,float Width=0,bool Center=false);
 float Paragraph(const FString& S,float X,float Y,float Width,float Size,FLinearColor C,bool Render=true);
 void Button(int32 Id,const FString& Title,float X,float Y,float Width,float Height,bool Active=false,bool Muted=false);
 void Main();
 void Overlay();
 FString Narrative(int32 Index) const;
};
