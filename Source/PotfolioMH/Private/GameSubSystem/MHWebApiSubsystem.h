// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "http.h"
#include "MHWebApiSubsystem.generated.h"

USTRUCT(BlueprintType)
struct FLoginRequest
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "Login")
	FString UserName;

	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "Login")
	FString Password;
};

USTRUCT()
struct FLoginResponse
{
	GENERATED_BODY()

	UPROPERTY()
	FString TokenType;

	UPROPERTY()
	FString AccessToken;

	UPROPERTY()
	int32 ExpiresIn = 0;

	UPROPERTY()
	FString RefreshToken;
};

USTRUCT(BlueprintType)
struct FMHCharacterEquipment
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Character")
	FString SlotKey;

	UPROPERTY(BlueprintReadOnly, Category = "Character")
	FString DefinitionKey;

	UPROPERTY(BlueprintReadOnly, Category = "Character")
	bool TwoHanded = false;
};

USTRUCT(BlueprintType)
struct FMHCharacterSummary
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Character")
	FGuid CharacterId;

	UPROPERTY(BlueprintReadOnly, Category = "Character")
	FString DisplayName;

	UPROPERTY(BlueprintReadOnly, Category = "Character")
	int32 Level = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Character")
	FString ClassName;

	UPROPERTY(BlueprintReadOnly, Category = "Character")
	TArray<FMHCharacterEquipment> Equipment;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnLoginSuccessSignature, bool, bSuccess, FString, Message);

DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnGetCharactersSignature, bool, bSuccess, FString, Message, const TArray<FMHCharacterSummary>&, Characters);

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnCreateCharacterSuccessSignature, bool, bSuccess, FString, Message);


/**
 * 
 */
UCLASS(BlueprintType)
class UMHWebApiSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

private:

	FString LoginUrl = TEXT("http://localhost:18080/api/auth/login");

	FString CharacterSelectUrl = TEXT("http://localhost:18080/api/characters");

	FLoginResponse AuthToken;

// DELEGATE
public:
	UPROPERTY(BlueprintAssignable, Category = "Login/Event")
	FOnLoginSuccessSignature OnLoginCompleted;
	
	UPROPERTY(BlueprintAssignable, Category = "Characters/Event")
	FOnGetCharactersSignature OnGetCharacters;

	UPROPERTY(BlueprintAssignable, Category = "Characters/Event")
	FOnCreateCharacterSuccessSignature OnCreateCharacter;

// API CALL
public:
	UFUNCTION(BlueprintCallable, Category = "Login")
	void WebLogin(const FLoginRequest& LoginRequest);

	UFUNCTION(BlueprintCallable, Category = "Characters")
	void GetCharacters();

	UFUNCTION(BlueprintCallable, Category = "Characters")
	void CreateCharacters();

// HANDLE
private:
	void HandleLoginResponse(FHttpRequestPtr Request, FHttpResponsePtr Response, bool bConnectedSuccessfully);

	void HandleGetCharactersResponse(FHttpRequestPtr Request, FHttpResponsePtr Response, bool bConnectedSuccessfully);

	void HandleCreateCharacterResponse(FHttpRequestPtr Request, FHttpResponsePtr Response, bool bConnectedSuccessfully);
};
