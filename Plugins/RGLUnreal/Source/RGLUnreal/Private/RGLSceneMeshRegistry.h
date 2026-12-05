#pragma once

#include "Components/StaticMeshComponent.h"
#include "Misc/ScopeLock.h"

/** GT-owned registrations. Transform notifications only enqueue stable weak keys. */
class FRGLSceneMeshRegistry : public TSharedFromThis<FRGLSceneMeshRegistry, ESPMode::ThreadSafe>
{
public:
    using FKey = TWeakObjectPtr<UStaticMeshComponent>;

    void Register(UStaticMeshComponent* Component)
    {
        const FKey Key(Component);
        FRegistration& Entry = Entries.Add(Key);
        Entry.bDynamic = Component->Mobility != EComponentMobility::Static;
        Entry.Handle = Component->TransformUpdated.AddSP(AsShared(), &FRGLSceneMeshRegistry::OnTransform, Key);
    }

    void Remove(const FKey& Key)
    {
        FRegistration Entry;
        if (Entries.RemoveAndCopyValue(Key, Entry))
        {
            if (auto* Component = Key.Get())
                Component->TransformUpdated.Remove(Entry.Handle);
        }
        FScopeLock Lock(&DirtyLock);
        Dirty.Remove(Key);
    }

    // ClearScene owns the GT reference. A transform callback may briefly hold another.
    void DetachFromComponents()
    {
        check(IsInGameThread());
        for (const auto& Pair : Entries)
            if (auto* Component = Pair.Key.Get())
                Component->TransformUpdated.Remove(Pair.Value.Handle);
        Entries.Empty();
    }

    void Gather(TSet<FKey>& Pending, TArray<FKey>& Stale, int32& DynamicCount)
    {
        {
            FScopeLock Lock(&DirtyLock);
            Swap(Dirty, Pending);
        }
        // UnregisterComponent need not destroy the object or emit a transform event.
        for (auto& Pair : Entries)
        {
            auto* Component = Pair.Key.Get();
            if (!Component || !Component->IsRegistered())
            {
                Stale.Add(Pair.Key);
                Pending.Remove(Pair.Key);
                continue;
            }
            const bool bDynamic = Component->Mobility != EComponentMobility::Static;
            if (bDynamic != Pair.Value.bDynamic)
            {
                Pending.Add(Pair.Key);
                Pair.Value.bDynamic = bDynamic;
            }
            DynamicCount += bDynamic;
        }
    }

    void MarkDirty(const FKey& Key)
    {
        FScopeLock Lock(&DirtyLock);
        Dirty.Add(Key);
    }

private:
    struct FRegistration
    {
        FDelegateHandle Handle;
        bool bDynamic = false;
    };
    void OnTransform(USceneComponent*, EUpdateTransformFlags, ETeleportType, FKey Key)
    {
        MarkDirty(Key);
    }
    TMap<FKey, FRegistration> Entries;
    FCriticalSection DirtyLock;
    TSet<FKey> Dirty;
};
