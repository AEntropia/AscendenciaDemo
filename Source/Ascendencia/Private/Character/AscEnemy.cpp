// Fill out your copyright notice in the Description page of Project Settings.


#include "Character/AscEnemy.h"

#include "AbilitySystem/AscAbilitySystemComponent.h"
#include "AbilitySystem/AscAttributeSet.h"
#include "Ascendencia/Ascendencia.h"
#include "Components/WidgetComponent.h"
#include "UI/Widget/EnemyHealthBarWidget.h"
#include "UI/WidgetController/EnemyHealthBarController.h"


AAscEnemy::AAscEnemy()
{
	GetMesh()->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	GetMesh()->SetRenderCustomDepth(false);
	GetMesh()->SetCustomDepthStencilValue(CUSTOM_DEPTH_RED);
	WeaponsConstruction();
	
	AbilitySystemComponent = CreateDefaultSubobject<UAscAbilitySystemComponent>("AbilitySystemComponent");
	
	AttributeSet = CreateDefaultSubobject<UAscAttributeSet>("AttributeSet");

	HealthBarComponent = CreateDefaultSubobject<UWidgetComponent>(TEXT("HealthBarComponent"));
	HealthBarComponent->SetupAttachment(GetRootComponent());
	HealthBarComponent->SetRelativeLocation(FVector(0.f, 0.f, 120.f));
	HealthBarComponent->SetWidgetSpace(EWidgetSpace::Screen);
	HealthBarComponent->SetDrawSize(FVector2D(100.f, 12.f));
	HealthBarComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void AAscEnemy::HighlightActor()
{
	CustomDepthOn();
}

void AAscEnemy::UnHighlightActor()
{
	CustomDepthOff();
}

void AAscEnemy::OnDeath()
{
	Super::OnDeath();
	HealthBarComponent->SetVisibility(false);
	CustomDepthOff();
	SetActorEnableCollision(false);
	SetLifeSpan(5.f);
}

void AAscEnemy::CustomDepthOn()
{
	GetMesh()->SetRenderCustomDepth(true);
	if (RightWeaponMesh)
	{
		RightWeaponMesh->SetRenderCustomDepth(true);
	}
	if (LeftWeaponMesh)
	{
		LeftWeaponMesh->SetRenderCustomDepth(true);
	}
}

void AAscEnemy::CustomDepthOff()
{
	GetMesh()->SetRenderCustomDepth(false);
	if (RightWeaponMesh)
	{
		RightWeaponMesh->SetRenderCustomDepth(false);
	}
	if (LeftWeaponMesh)
	{
		LeftWeaponMesh->SetRenderCustomDepth(false);
	}
}

void AAscEnemy::WeaponsConstruction()
{
	if (RightWeaponMesh)
	{
		RightWeaponMesh->SetRenderCustomDepth(false);
		RightWeaponMesh->SetCustomDepthStencilValue(CUSTOM_DEPTH_RED);
	}
	if (LeftWeaponMesh)
	{
		LeftWeaponMesh->SetRenderCustomDepth(false);
		LeftWeaponMesh->SetCustomDepthStencilValue(CUSTOM_DEPTH_RED);
	}
}

void AAscEnemy::BeginPlay()
{
	Super::BeginPlay();
	
	InitAbilityActorInfo();
	InitHealthBar();
}

void AAscEnemy::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (HealthBarController)
	{
		HealthBarController->UnbindCallbacks();
		HealthBarController = nullptr;
	}
	Super::EndPlay(EndPlayReason);
}

void AAscEnemy::InitHealthBar()
{
	if (GetNetMode() == NM_DedicatedServer || !HealthBarComponent->GetWidgetClass())
	{
		return;
	}

	HealthBarComponent->InitWidget();
	UEnemyHealthBarWidget* Widget = Cast<UEnemyHealthBarWidget>(HealthBarComponent->GetUserWidgetObject());
	if (!ensureMsgf(Widget, TEXT("%s requires an EnemyHealthBarWidget in HealthBarComponent."), *GetName()))
	{
		return;
	}

	HealthBarController = NewObject<UEnemyHealthBarController>(this);
	HealthBarController->SetWidgetControllerParams(FWidgetControllerParams(nullptr, nullptr, AbilitySystemComponent, AttributeSet));
	HealthBarController->OnHealthPercentChanged.BindUObject(Widget, &UEnemyHealthBarWidget::SetHealthPercent);
	Widget->SetWidgetController(HealthBarController);
	HealthBarController->BindCallbacksToDependencies();
	HealthBarController->BroadcastInitialValues();
}

void AAscEnemy::InitAbilityActorInfo()
{
	AbilitySystemComponent->InitAbilityActorInfo(this, this);
	InitializeTurnAttributes();
	Cast<UAscAbilitySystemComponent>(AbilitySystemComponent)->AbilityActorInfoSet();
	GrantBasicAttack();
}
