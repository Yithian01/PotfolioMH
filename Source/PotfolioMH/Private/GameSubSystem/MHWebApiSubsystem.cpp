// Fill out your copyright notice in the Description page of Project Settings.


#include "GameSubSystem/MHWebApiSubsystem.h"
#include "JsonObjectConverter.h"
#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"
#include "HAL/PlatformProcess.h"

static FString MakeJsonFromLoginRequest(const FLoginRequest& Data)
{
	TSharedPtr<FJsonObject> JsonObject = MakeShareable(new FJsonObject());

	JsonObject->SetStringField(TEXT("UserName"), Data.UserName);

	JsonObject->SetStringField(TEXT("Password"), Data.Password);

	FString JsonString;

	TSharedPtr<TJsonWriter<>> Writer = TJsonWriterFactory<>::Create(&JsonString);

	FJsonSerializer::Serialize(JsonObject.ToSharedRef(), *Writer);

	return JsonString;
}

static bool MakeJsonFromCreateCharacterRequest(const FMHCreateCharacterRequest& Data, FString& OutJson, FString& OutError)
{
	const FString DisplayName = Data.DisplayName.TrimStartAndEnd();
	if (DisplayName.Len() < 2 || DisplayName.Len() > 48)
	{
		OutError = TEXT("캐릭터 이름을 2자 이상 48자 이하로 입력해 주세요.");
		return false;
	}

	FString ClassKey;
	switch (Data.CharacterClass)
	{
	case EMHCharacterClass::Warrior:
		ClassKey = TEXT("warrior");
		break;
	case EMHCharacterClass::Rogue:
		ClassKey = TEXT("rouge"); 
		break;
	case EMHCharacterClass::Mage:
		ClassKey = TEXT("mage");
		break;
	default:
		OutError = TEXT("캐릭터 직업을 선택해 주세요.");
		return false;
	}

	const TSharedRef<FJsonObject> JsonObject = MakeShared<FJsonObject>();
	JsonObject->SetStringField(TEXT("displayName"), DisplayName);
	JsonObject->SetStringField(TEXT("classKey"), ClassKey);
	if (!FJsonSerializer::Serialize(JsonObject, TJsonWriterFactory<>::Create(&OutJson)))
	{
		OutError = TEXT("캐릭터 생성 요청을 구성할 수 없습니다.");
		return false;
	}
	return true;
}

void UMHWebApiSubsystem::WebLogin(const FLoginRequest& LoginRequest)
{
	FString JsonBody = MakeJsonFromLoginRequest(LoginRequest);

	TSharedRef<IHttpRequest, ESPMode::ThreadSafe> Request = FHttpModule::Get().CreateRequest();

	Request->SetURL(LoginUrl);

	Request->SetVerb(TEXT("POST"));

	Request->SetHeader(TEXT("Content-Type"), TEXT("application/json"));

	Request->SetContentAsString(JsonBody);

	// Complete -> bind Function
	Request->OnProcessRequestComplete().BindUObject(this, &UMHWebApiSubsystem::HandleLoginResponse);

	Request->ProcessRequest();
}

void UMHWebApiSubsystem::OpenRegistPage()
{
	FPlatformProcess::LaunchURL(*RegisterPageUrl, nullptr, nullptr);
}

void UMHWebApiSubsystem::GetCharacters()
{
	if (AuthToken.AccessToken.IsEmpty())
	{
		OnGetCharacters.Broadcast(false, TEXT("로그인이 필요합니다."), {});
		return;
	}

	TSharedRef<IHttpRequest, ESPMode::ThreadSafe> Request = FHttpModule::Get().CreateRequest();
	Request->SetURL(CharacterSelectUrl);

	Request->SetVerb(TEXT("GET"));

	Request->SetHeader(TEXT("Authorization"), FString::Printf(TEXT("Bearer %s"), *AuthToken.AccessToken));

	// Complete -> bind Function
	Request->OnProcessRequestComplete().BindUObject(this, &UMHWebApiSubsystem::HandleGetCharactersResponse);

	Request->ProcessRequest();
}

void UMHWebApiSubsystem::CreateCharacters(const FMHCreateCharacterRequest& CreateRequest)
{
	if (AuthToken.AccessToken.IsEmpty())
	{
		OnCreateCharacter.Broadcast(false, TEXT("로그인이 필요합니다."));
		return;
	}

	FString JsonBody;
	FString Error;
	if (!MakeJsonFromCreateCharacterRequest(CreateRequest, JsonBody, Error))
	{
		OnCreateCharacter.Broadcast(false, Error);
		return;
	}

	TSharedRef<IHttpRequest, ESPMode::ThreadSafe> Request = FHttpModule::Get().CreateRequest();
	Request->SetURL(CharacterSelectUrl);

	Request->SetVerb(TEXT("POST"));

	Request->SetHeader(TEXT("Authorization"), FString::Printf(TEXT("Bearer %s"), *AuthToken.AccessToken));
	Request->SetHeader(TEXT("Content-Type"), TEXT("application/json"));

	Request->SetContentAsString(JsonBody);

	// Complete -> bind Function
	Request->OnProcessRequestComplete().BindUObject(this, &UMHWebApiSubsystem::HandleCreateCharacterResponse);

	Request->ProcessRequest();
}

void UMHWebApiSubsystem::DeleteCharacters(const FMHDeleteCharacterRequest& DeleteRequest)
{
	if (AuthToken.AccessToken.IsEmpty())
	{
		OnDeleteCharacter.Broadcast(false, TEXT("로그인이 필요합니다."));
		return;
	}

	if (!DeleteRequest.CharacterId.IsValid())
	{
		OnDeleteCharacter.Broadcast(false, TEXT("삭제할 캐릭터를 선택해 주세요."));
		return;
	}

	TSharedRef<IHttpRequest, ESPMode::ThreadSafe> Request = FHttpModule::Get().CreateRequest();
	Request->SetURL(CharacterSelectUrl + TEXT("/") + DeleteRequest.CharacterId.ToString(EGuidFormats::DigitsWithHyphens));
	Request->SetVerb(TEXT("DELETE"));
	Request->SetHeader(TEXT("Authorization"), FString::Printf(TEXT("Bearer %s"), *AuthToken.AccessToken));
	Request->OnProcessRequestComplete().BindUObject(this, &UMHWebApiSubsystem::HandleDeleteCharacterResponse);
	Request->ProcessRequest();
}

void UMHWebApiSubsystem::GetCharacterInGameData(FGuid CharacterId, const FMHEntryResponse& Completion)
{
	if (AuthToken.AccessToken.IsEmpty())
	{
		Completion.ExecuteIfBound({}, TEXT("로그인이 필요합니다."));
		return;
	}

	const auto Request = FHttpModule::Get().CreateRequest();
	Request->SetVerb(TEXT("GET"));
	Request->SetURL(CharacterSelectUrl / CharacterId.ToString(EGuidFormats::DigitsWithHyphens) / TEXT("ingame-data"));
	Request->SetHeader(TEXT("Authorization"), TEXT("Bearer ") + AuthToken.AccessToken);
	Request->OnProcessRequestComplete().BindUObject(this,
		&UMHWebApiSubsystem::HandleGetCharacterInGameDataResponse, Completion);
	if (!Request->ProcessRequest())
		Completion.ExecuteIfBound({}, TEXT("캐릭터 데이터 요청을 시작할 수 없습니다."));
}

void UMHWebApiSubsystem::HandleLoginResponse(FHttpRequestPtr Request, FHttpResponsePtr Response, bool bConnectedSuccessfully)
{
	if (!bConnectedSuccessfully || !Response.IsValid())
	{
		OnLoginCompleted.Broadcast(false, TEXT("로그인 서버에 연결할 수 없습니다."));
		return;
	}

	const int32 StatusCode = Response->GetResponseCode();
	if (StatusCode < 200 || StatusCode >= 300)
	{
		OnLoginCompleted.Broadcast(false, FString::Printf(TEXT("로그인 실패 (HTTP %d)"), StatusCode));
		return;
	}

	FLoginResponse Parsed;
	const FString Body = Response->GetContentAsString();
	if (Body.IsEmpty() || !FJsonObjectConverter::JsonObjectStringToUStruct(Body, &Parsed)
		|| !Parsed.TokenType.Equals(TEXT("Bearer"), ESearchCase::IgnoreCase)
		|| Parsed.AccessToken.IsEmpty() || Parsed.RefreshToken.IsEmpty() || Parsed.ExpiresIn <= 0)
	{
		OnLoginCompleted.Broadcast(false, TEXT("로그인 응답 형식이 올바르지 않습니다."));
		return;
	}

	AuthToken = MoveTemp(Parsed);
	OnLoginCompleted.Broadcast(true, TEXT("로그인 성공"));
}

void UMHWebApiSubsystem::HandleGetCharactersResponse(FHttpRequestPtr Request, FHttpResponsePtr Response, bool bConnectedSuccessfully)
{
	if (!bConnectedSuccessfully || !Response.IsValid())
	{
		OnGetCharacters.Broadcast(false, TEXT("캐릭터 목록 서버에 연결할 수 없습니다."), {});
		return;
	}

	const int32 StatusCode = Response->GetResponseCode();
	if (StatusCode == 401)
	{
		OnGetCharacters.Broadcast(false, TEXT("다시 로그인해 주세요."), {});
		return;
	}
	if (StatusCode < 200 || StatusCode >= 300)
	{
		OnGetCharacters.Broadcast(false, FString::Printf(TEXT("캐릭터 목록 조회 실패 (HTTP %d)"), StatusCode), {});
		return;
	}

	const FString Body = Response->GetContentAsString();
	TArray<FMHCharacterSummary> Characters;
	if (Body.IsEmpty() || !FJsonObjectConverter::JsonArrayStringToUStruct(Body, &Characters, 0, 0, true))
	{
		OnGetCharacters.Broadcast(false, TEXT("캐릭터 목록 응답 형식이 올바르지 않습니다."), {});
		return;
	}

	OnGetCharacters.Broadcast(true, FString(), Characters);
}

void UMHWebApiSubsystem::HandleCreateCharacterResponse(FHttpRequestPtr Request, FHttpResponsePtr Response, bool bConnectedSuccessfully)
{
	if (!bConnectedSuccessfully || !Response.IsValid())
	{
		OnCreateCharacter.Broadcast(false, TEXT("캐릭터 생성 서버에 연결할 수 없습니다."));
		return;
	}

	const int32 StatusCode = Response->GetResponseCode();
	if (StatusCode != 201)
	{
		OnCreateCharacter.Broadcast(false, FString::Printf(TEXT("캐릭터 생성 실패 (HTTP %d)"), StatusCode));
		return;
	}

	OnCreateCharacter.Broadcast(true, FString());
	GetCharacters();
}

void UMHWebApiSubsystem::HandleDeleteCharacterResponse(FHttpRequestPtr Request, FHttpResponsePtr Response, bool bConnectedSuccessfully)
{
	if (!bConnectedSuccessfully || !Response.IsValid())
	{
		OnDeleteCharacter.Broadcast(false, TEXT("서버에 연결할 수 없습니다."));
		return;
	}

	const int32 StatusCode = Response->GetResponseCode();
	switch (StatusCode)
	{
	case 204:
		OnDeleteCharacter.Broadcast(true, FString());
		GetCharacters();
		break;
	case 404:
		OnDeleteCharacter.Broadcast(false, TEXT("삭제할 캐릭터를 찾을 수 없습니다."));
		GetCharacters();
		break;
	case 401:
		OnDeleteCharacter.Broadcast(false, TEXT("다시 로그인해 주세요."));
		break;
	case 403:
		OnDeleteCharacter.Broadcast(false, TEXT("캐릭터를 삭제할 권한이 없습니다."));
		break;
	default:
		OnDeleteCharacter.Broadcast(false, FString::Printf(TEXT("캐릭터 삭제 실패 (HTTP %d)"), StatusCode));
		break;
	}
}

void UMHWebApiSubsystem::HandleGetCharacterInGameDataResponse(FHttpRequestPtr Request, FHttpResponsePtr Response,
	bool bConnectedSuccessfully, FMHEntryResponse Completion)
{
	FMHCharacterInGameData Data;
	FString Error;
	if (!bConnectedSuccessfully || !Response)
		Error = TEXT("캐릭터 데이터 서버에 연결할 수 없습니다.");
	else if (Response->GetResponseCode() != 200)
		Error = FString::Printf(TEXT("캐릭터 데이터 조회 실패 (HTTP %d)"), Response->GetResponseCode());
	else if (!FMHCharacterInGameData::Parse(Response->GetContentAsString(), Data))
		Error = TEXT("캐릭터 데이터 응답 형식이 올바르지 않습니다.");
	Completion.ExecuteIfBound(MoveTemp(Data), MoveTemp(Error));
}
