#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"

namespace MHComponentUtils
{
    template<typename T>
    T* GetOrCacheComponent(AActor* Owner, TObjectPtr<T>& ComponentRef)
    {
        if (IsValid(ComponentRef.Get()))
        {
            return ComponentRef.Get();
        }

        if (!IsValid(Owner))
        {
            return nullptr;
        }

        ComponentRef = Owner->FindComponentByClass<T>();
        return ComponentRef.Get();
    }
}
