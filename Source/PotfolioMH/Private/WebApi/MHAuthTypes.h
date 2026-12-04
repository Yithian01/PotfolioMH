#pragma once

#include "CoreMinimal.h"
#include "MHAuthTypes.generated.h"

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