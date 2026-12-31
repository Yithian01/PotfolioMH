#include "Animation/Notifies/Combat/Attack/MHAttackNotify.h"

#include "Characters/MHInGameCharacter.h"
#include "Characters/Monster/MHMonsterCharacter.h"
#include "Characters/Player/MHPlayerCharacter.h"
#include "Components/Combat/MHCombatComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/Stats/MHStatComponent.h"
#include "GameFramework/Actor.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"

void UMHAttackNotify::Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference)
{
    if (!UsesNativeAttackTrace())
    {
        Super::Notify(MeshComp, Animation, EventReference);
        return;
    }

    if (!IsValid(MeshComp))
    {
        return;
    }

    AActor* Attacker = MeshComp->GetOwner();

    if (!IsValid(Attacker) || !Attacker->HasAuthority())
    {
        return;
    }

    if (Attacker->GetNetMode() == NM_Client)
    {
        return;
    }

    FVector Start = FVector::ZeroVector;
    FVector End = FVector::ZeroVector;
    double Radius = 0.0;

    if (!GetAttackTraceRange(
        MeshComp,
        Attacker,
        Start,
        End,
        Radius))
    {
        return;
    }

    TArray<FHitResult> Hits;

    if (!PerformAttackTrace(
        Attacker,
        Start,
        End,
        Radius,
        Hits))
    {
        return;
    }

    ProcessAttackHits(Attacker, Hits);
}

// Attack implementation
bool UMHAttackNotify::UsesNativeAttackTrace() const
{
    return false;
}

bool UMHAttackNotify::GetAttackTraceRange(
    const USkeletalMeshComponent* MeshComp,
    AActor* Attacker,
    FVector& OutStart,
    FVector& OutEnd,
    double& OutRadius) const
{
    OutStart = FVector::ZeroVector;
    OutEnd = FVector::ZeroVector;
    OutRadius = 0.0;

    return false;
}

FVector UMHAttackNotify::GetAttackDirection(const AActor* Attacker, const FHitResult& HitInfo) const
{
    const AActor* Target = HitInfo.GetActor();

    if (!IsValid(Attacker) || !IsValid(Target))
    {
        return FVector::ZeroVector;
    }

    const FVector Direction = Target->GetActorLocation() - Attacker->GetActorLocation();

    return Direction.GetSafeNormal2D();
}

AActor* UMHAttackNotify::GetDamageCauser(AActor* Attacker) const
{
    return nullptr;
}

// Weapon range queries
bool UMHAttackNotify::GetWeaponAttackRange(AActor* Attacker, double& OutRadius, double& OutDistance) const
{
    OutRadius = 0.0;
    OutDistance = 0.0;

    if (!IsValid(Attacker))
    {
        return false;
    }

    UMHCombatComponent* CombatComponent = Attacker->FindComponentByClass<UMHCombatComponent>();

    if (!IsValid(CombatComponent))
    {
        return false;
    }

    return CombatComponent->GetMeleeAttackRange(OutRadius, OutDistance);
}

// Attack trace
bool UMHAttackNotify::PerformAttackTrace(
    AActor* Attacker,
    const FVector& Start,
    const FVector& End,
    double Radius,
    TArray<FHitResult>& OutHits) const
{
    OutHits.Reset();

    if (!IsValid(Attacker))
    {
        return false;
    }

    if (!FMath::IsFinite(Radius) || Radius <= 0.0 ||
        Radius > MAX_flt)
    {
        return false;
    }

    if (Start.ContainsNaN() || End.ContainsNaN())
    {
        return false;
    }

    if (ObjectTypes.IsEmpty())
    {
        return false;
    }

    TArray<AActor*> ActorsToIgnore;
    ActorsToIgnore.Add(Attacker);

    EDrawDebugTrace::Type DebugType = EDrawDebugTrace::None;

    if (bDrawDebug)
    {
        DebugType = EDrawDebugTrace::ForDuration;
    }

    UKismetSystemLibrary::SphereTraceMultiForObjects(
        Attacker,
        Start,
        End,
        static_cast<float>(Radius),
        ObjectTypes,
        false,
        ActorsToIgnore,
        DebugType,
        OutHits,
        true
    );

    return !OutHits.IsEmpty();
}

bool UMHAttackNotify::IsValidAttackTarget(const AActor* Attacker, const AMHInGameCharacter* Target) const
{
    if (!IsValid(Attacker) || !IsValid(Target))
    {
        return false;
    }

    if (Attacker == Target)
    {
        return false;
    }

    if (Attacker->IsA<AMHMonsterCharacter>())
    {
        return Target->IsA<AMHPlayerCharacter>();
    }

    return true;
}

// Hit processing
void UMHAttackNotify::ProcessAttackHits(AActor* Attacker, const TArray<FHitResult>& Hits) const
{
    if (!IsValid(Attacker) || Hits.IsEmpty())
    {
        return;
    }

    const float AttackPower = static_cast<float>(GetNotifyAttackPower(Attacker));

    if (!FMath::IsFinite(AttackPower) || AttackPower <= 0.0f)
    {
        return;
    }

    TSet<AActor*> ProcessedActors;
    int32 HitCount = 0;

    for (const FHitResult& HitInfo : Hits)
    {
        AMHInGameCharacter* Target = Cast<AMHInGameCharacter>(HitInfo.GetActor());

        if (!IsValidAttackTarget(Attacker, Target))
        {
            continue;
        }

        if (ProcessedActors.Contains(Target))
        {
            continue;
        }

        ProcessedActors.Add(Target);

        const FVector AttackDirection = GetAttackDirection(Attacker, HitInfo);

        ApplyAttackPointDamage(
            Target,
            AttackPower,
            AttackDirection,
            HitInfo,
            nullptr,
            GetDamageCauser(Attacker)
        );

        ++HitCount;

        if (MaxHitTargets > 0 && HitCount >= MaxHitTargets)
        {
            break;
        }
    }
}

// Damage queries
double UMHAttackNotify::GetNotifyAttackPower(const AActor* Attacker) const
{
    const UMHStatComponent* Stats = nullptr;

    if (IsValid(Attacker))
    {
        Stats = Attacker->FindComponentByClass<UMHStatComponent>();
    }

    if (IsValid(Stats))
    {
        return Stats->GetAttackPower(DamageKind);
    }

    if (DamageKind == EMHDamageKind::Physical)
    {
        return UMHStatComponent::DefaultPhysicalAttack;
    }

    return 0.0;
}

// Damage operations
float UMHAttackNotify::ApplyAttackPointDamage(
    AActor* DamagedActor,
    float BaseDamage,
    FVector HitFromDirection,
    const FHitResult& HitInfo,
    AController* EventInstigator,
    AActor* DamageCauser) const
{
    if (!IsValid(DamagedActor) || !DamagedActor->HasAuthority())
    {
        return 0.0f;
    }

    if (DamagedActor->GetNetMode() == NM_Client)
    {
        return 0.0f;
    }

    if (!FMath::IsFinite(BaseDamage) || BaseDamage <= 0.0f)
    {
        return 0.0f;
    }

    const UMHStatComponent* Stats =
        DamagedActor->FindComponentByClass<UMHStatComponent>();

    float Damage = BaseDamage;

    if (IsValid(Stats))
    {
        Damage = static_cast<float>(
            Stats->CalculateDamageAfterDefense(
                BaseDamage,
                DamageKind
            )
            );
    }

    return UGameplayStatics::ApplyPointDamage(
        DamagedActor,
        Damage,
        HitFromDirection,
        HitInfo,
        EventInstigator,
        DamageCauser,
        nullptr
    );
}
