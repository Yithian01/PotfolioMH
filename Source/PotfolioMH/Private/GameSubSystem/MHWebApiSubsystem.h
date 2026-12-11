// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "http.h"
#include "WebApi/MHAuthTypes.h"
#include "WebApi/MHCharacterApiTypes.h"
#include "WebApi/MHCharacterInGameData.h"
#include "MHWebApiSubsystem.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnLoginSuccessSignature, bool, bSuccess, FString, Message);

DECLARE_DELEGATE_TwoParams(FMHEntryResponse, FMHCharacterInGameData, FString);

DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnGetCharactersSignature, bool, bSuccess, FString, Message, const TArray<FMHCharacterSummary>&, Characters);

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnCreateCharacterSuccessSignature, bool, bSuccess, FString, Message);

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnDeleteCharacterSuccessSignature, bool, bSuccess, FString, Message);

/**
 * 
 */
UCLASS(BlueprintType)
class UMHWebApiSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

	// Variant
private:
	FLoginResponse AuthToken;

	FString LoginUrl = TEXT("http://localhost:18080/api/auth/login");

	FString RegisterPageUrl = TEXT("http://localhost:18080/signup");
	
	FString CharacterSelectUrl = TEXT("http://localhost:18080/api/characters");

	// Api Request
public:
	UFUNCTION(BlueprintCallable, Category = "Login")
	void WebLogin(const FLoginRequest& LoginRequest);

	UFUNCTION(BlueprintCallable, Category = "Characters")
	void OpenRegistPage();

	UFUNCTION(BlueprintCallable, Category = "Characters")
	void GetCharacters();

	UFUNCTION(BlueprintCallable, Category = "Characters")
	void CreateCharacters(const FMHCreateCharacterRequest& CreateRequest);

	UFUNCTION(BlueprintCallable, Category = "Characters")
	void DeleteCharacters(const FMHDeleteCharacterRequest& DeleteRequest);

	void GetCharacterInGameData(FGuid CharacterId, const FMHEntryResponse& Completion);

	// Delegate
public:
	UPROPERTY(BlueprintAssignable, Category = "Login/Event")
	FOnLoginSuccessSignature OnLoginCompleted;

	UPROPERTY(BlueprintAssignable, Category = "Characters/Event")
	FOnGetCharactersSignature OnGetCharacters;

	UPROPERTY(BlueprintAssignable, Category = "Characters/Event")
	FOnCreateCharacterSuccessSignature OnCreateCharacter;

	UPROPERTY(BlueprintAssignable, Category = "Characters/Event")
	FOnDeleteCharacterSuccessSignature OnDeleteCharacter;

	// Api Response Handle
private:
	void HandleLoginResponse(FHttpRequestPtr Request, FHttpResponsePtr Response, bool bConnectedSuccessfully);

	void HandleGetCharactersResponse(FHttpRequestPtr Request, FHttpResponsePtr Response, bool bConnectedSuccessfully);

	void HandleCreateCharacterResponse(FHttpRequestPtr Request, FHttpResponsePtr Response, bool bConnectedSuccessfully);

	void HandleDeleteCharacterResponse(FHttpRequestPtr Request, FHttpResponsePtr Response, bool bConnectedSuccessfully);

	void HandleGetCharacterInGameDataResponse(FHttpRequestPtr Request, FHttpResponsePtr Response, bool bConnectedSuccessfully, FMHEntryResponse Completion);
};
