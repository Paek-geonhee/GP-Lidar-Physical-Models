#pragma once

#include "CoreMinimal.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "RGLAPI.h"

namespace RGLGraphSubmissionAudit
{
inline bool IsEnabled()
{
    static const bool bEnabled = FParse::Param(FCommandLine::Get(), TEXT("RGLBeamSubmitAudit"));
    return bEnabled;
}

/** Observe the actual native submission, including failures, without introducing a GPU wait. */
inline rgl_status_t Run(rgl_node_t Root, const TCHAR* Kind, uint64 StampNs = 0,
    int32 RayCount = 0, const TCHAR* Members = TEXT(""), const FGuid* WorldId = nullptr)
{
    const rgl_status_t Status = rgl_graph_run(Root);
    if (IsEnabled())
    {
        const FString World = WorldId ? WorldId->ToString(EGuidFormats::Digits) : TEXT("-");
        UE_LOG(LogTemp, Display, TEXT("RGL_GRAPH_SUBMIT kind=%s stamp=%llu rays=%d status=%d members=%s world=%s"),
            Kind, StampNs, RayCount, static_cast<int32>(Status), Members, *World);
    }
    return Status;
}
}
