#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/GameModeBase.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "LearningAgentsManager.h"
#include "SortWorld.generated.h"
class UStaticMeshComponent;
class UBoxComponent;
class ASortManager;
UCLASS(Blueprintable)
class ROBOTLEARNING_API ASortCup:public AActor {
 GENERATED_BODY()
public:
 ASortCup();
 UPROPERTY(VisibleAnywhere,BlueprintReadOnly) TObjectPtr<UStaticMeshComponent> Mesh;
 UPROPERTY(EditAnywhere,BlueprintReadWrite) bool IsBlue=true;
 void Place(FVector P,bool Blue);
};
UCLASS(Blueprintable)
class ROBOTLEARNING_API ASortWasteCup:public ASortCup { GENERATED_BODY() public: ASortWasteCup(){IsBlue=false;} };
UCLASS(Blueprintable)
class ROBOTLEARNING_API ASortGoal:public AActor {
 GENERATED_BODY()
public:
 ASortGoal();
 UPROPERTY(VisibleAnywhere,BlueprintReadOnly) TObjectPtr<UBoxComponent> Zone;
 UPROPERTY(VisibleAnywhere,BlueprintReadOnly) TObjectPtr<UStaticMeshComponent> Marker;
};
UCLASS(Blueprintable)
class ROBOTLEARNING_API ASortArena:public AActor { GENERATED_BODY() public: ASortArena(); };
UCLASS(Blueprintable)
class ROBOTLEARNING_API ASortRobot:public APawn {
 GENERATED_BODY()
public:
 ASortRobot(); virtual void Tick(float Dt) override;
 UPROPERTY(VisibleAnywhere,BlueprintReadOnly) TObjectPtr<UStaticMeshComponent> Body;
 UPROPERTY(VisibleAnywhere,BlueprintReadOnly) TObjectPtr<UStaticMeshComponent> Nose;
 UPROPERTY(BlueprintReadOnly) TObjectPtr<ASortCup> Target;
 UPROPERTY(BlueprintReadOnly) TObjectPtr<ASortCup> Waste;
 UPROPERTY(BlueprintReadOnly) TObjectPtr<ASortGoal> Goal;
 UPROPERTY(BlueprintReadOnly) FVector Origin=FVector::ZeroVector;
 UPROPERTY(EditAnywhere,BlueprintReadWrite) float MaxSpeed=170;
 UPROPERTY(EditAnywhere,BlueprintReadWrite) float MaxTurn=150;
 UPROPERTY(EditAnywhere,BlueprintReadWrite) int32 Horizon=360;
 UPROPERTY(BlueprintReadOnly) int32 Steps=0;
 UPROPERTY(BlueprintReadOnly) int32 Outcome=0;
 UPROPERTY(BlueprintReadOnly) float EpisodeReturn=0;
 UPROPERTY(BlueprintReadOnly) float DiscountedReturn=0;
 UPROPERTY(BlueprintReadOnly) float LastReward=0;
 UPROPERTY(BlueprintReadOnly) int32 AgentId=-1;
 UPROPERTY(BlueprintReadOnly) TObjectPtr<ASortManager> Host;
 UFUNCTION(BlueprintCallable) void ResetEpisode();
 UFUNCTION(BlueprintCallable) void ApplyAction(float Linear,float Angular);
 UFUNCTION(BlueprintPure) TArray<float> Observe() const;
 UFUNCTION(BlueprintCallable) float SampleReward();
 UFUNCTION(BlueprintPure) int32 CompletionCode() const;
 void Configure(ASortManager* M,FVector Center,int32 Seed);
 bool HasCollector() const { return CollectorParts.Num()==5; }
 bool HadFrontPush() const { return bHadFrontPush; }
 bool HadWrongContact() const { return bWrongContact; }
 int32 FrontPushCount() const { return FrontPushFrames; }
 float EpisodeDifficulty() const { return SpawnDifficulty; }
private:
 void FrontContactStep(float Dt);
 UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> CollectorParts;
 UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> ForbiddenParts;
 uint8 GuideContactMask=0;
 bool bHadFrontPush=false,bWrongContact=false;
 int32 FrontPushFrames=0;
 FRandomStream Random;
 float Throttle=0,Steer=0,PrevRobot=0,PrevGoal=0,PrevBehind=0,PrevAlign=0,SpawnDifficulty=1;
 bool bWasteTouch=false,bWallTouch=false,bSampled=false,bLogged=false;
 float RobotDist() const; float GoalDist() const; float BehindDist() const; float Alignment() const; int32 DetectOutcome() const;
};
UCLASS(Blueprintable)
class ROBOTLEARNING_API ASortManager:public AActor {
 GENERATED_BODY()
public:
 ASortManager(); virtual void Tick(float Dt) override; virtual void EndPlay(const EEndPlayReason::Type Reason) override;
 UPROPERTY(VisibleAnywhere,BlueprintReadOnly) TObjectPtr<ULearningAgentsManager> AgentManager;
 UPROPERTY(EditAnywhere,BlueprintReadWrite) int32 ArenaCount=16;
 UPROPERTY(EditAnywhere,BlueprintReadWrite) int32 Seed=1234;
 UPROPERTY(EditAnywhere,BlueprintReadWrite) bool bAutoTrain=false;
 // Manual physics diagnostic: constant forward command, never used by PPO.
 UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Robot Learning|Diagnostics") bool bManualDriveTest=false;
 UPROPERTY(EditAnywhere,BlueprintReadWrite) bool bRandomize=true;
 UPROPERTY(EditAnywhere,BlueprintReadWrite) bool bUseGPU=false;
 UPROPERTY(EditAnywhere,BlueprintReadWrite) int32 TrainingIterations=5;
 UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Robot Learning|Curriculum") bool bUseCurriculum=true;
 UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Robot Learning|Curriculum",meta=(ClampMin="0.0",ClampMax="1.0")) float InitialCurriculumDifficulty=0.5f;
 float TrainingSpawnDifficulty() const { return bTrain&&bUseCurriculum?CurriculumDifficulty:1.f; }
 UPROPERTY(EditAnywhere,BlueprintReadWrite) TSubclassOf<ASortRobot> RobotClass;
 UPROPERTY(EditAnywhere,BlueprintReadWrite) TSubclassOf<ASortArena> ArenaClass;
 UPROPERTY(EditAnywhere,BlueprintReadWrite) TSubclassOf<ASortCup> CupClass;
 UPROPERTY(EditAnywhere,BlueprintReadWrite) TSubclassOf<ASortCup> WasteClass;
 UPROPERTY(EditAnywhere,BlueprintReadWrite) TSubclassOf<ASortGoal> GoalClass;
 UPROPERTY(BlueprintReadOnly) TArray<TObjectPtr<ASortRobot>> Robots;
 UPROPERTY(BlueprintReadOnly) TObjectPtr<UObject> Interactor;
 UPROPERTY(BlueprintReadOnly) TObjectPtr<UObject> Policy;
 UPROPERTY(BlueprintReadOnly) TObjectPtr<UObject> Critic;
 UPROPERTY(BlueprintReadOnly) TObjectPtr<UObject> TrainingEnv;
 UPROPERTY(BlueprintReadOnly) TObjectPtr<UObject> Trainer;
 UPROPERTY(BlueprintReadOnly) FString Status;
 UFUNCTION(BlueprintCallable) void InitializeSimulation();
 UFUNCTION(BlueprintCallable) void StepLearning();
 UFUNCTION(BlueprintCallable) void SaveNetworks();
 UFUNCTION(BlueprintCallable) void StartInference();
 UFUNCTION(BlueprintCallable) void StartTraining();
 UFUNCTION(BlueprintCallable) void StartManual();
 void Record(ASortRobot* Robot);
private:
 UPROPERTY() TArray<TObjectPtr<UObject>> Networks;
 bool bInitialized=false,bTrain=false,bInfer=false,bManual=false,bManualResetPending=false,bTrainingSeen=false,bInferenceStarted=false;
 uint64 LastDecisionFrame=MAX_uint64;
 float Accumulator=0;
 int32 Episodes=0,ModeEpisodes=0,ModeSuccesses=0;
 float CurriculumDifficulty=0.f;
 int32 StageEpisodes=0,StageSuccesses=0;
 FString CsvPath; void StopTrainer(); bool SetupLearning(bool Load);
};
UCLASS()
class ROBOTLEARNING_API ASortGameMode:public AGameModeBase { GENERATED_BODY() public: ASortGameMode(); virtual void BeginPlay() override; };
UCLASS()
class ROBOTLEARNING_API USortBlueprintLibrary:public UBlueprintFunctionLibrary {
 GENERATED_BODY()
public:
 UFUNCTION(BlueprintPure,Category="Robot Learning") static TArray<float> ReadObservation(UObject* Listener,int32 AgentId);
 UFUNCTION(BlueprintCallable,Category="Robot Learning") static void WriteAction(UObject* Listener,int32 AgentId,const TArray<float>& Values,bool bValid);
 UFUNCTION(BlueprintCallable,Category="Robot Learning") static float ReadReward(UObject* Listener,int32 AgentId);
 UFUNCTION(BlueprintPure,Category="Robot Learning") static bool IsTerminal(UObject* Listener,int32 AgentId);
 UFUNCTION(BlueprintPure,Category="Robot Learning") static bool IsTimeout(UObject* Listener,int32 AgentId);
 UFUNCTION(BlueprintCallable,Category="Robot Learning") static void ResetRobot(UObject* Listener,int32 AgentId);
};
