#include "RGLBlueprintLibrary.h"

#include "RGLAPI.h"
#include "RGLUnrealModule.h"

bool URGLBlueprintLibrary::IsRGLAvailable()
{
    return FRGLUnrealModule::IsAvailable() && FRGLUnrealModule::Get().IsNativeLibraryLoaded();
}

bool URGLBlueprintLibrary::GetRGLVersion(FString& OutVersion, FString& OutError)
{
    OutVersion.Reset();
    OutError.Reset();

    if (!IsRGLAvailable())
    {
        OutError = TEXT("RobotecGPULidar native library is not loaded.");
        return false;
    }

    int32 Major = 0;
    int32 Minor = 0;
    int32 Patch = 0;
    const rgl_status_t Status = rgl_get_version_info(&Major, &Minor, &Patch);
    if (Status != RGL_SUCCESS)
    {
        const char* Error = nullptr;
        rgl_get_last_error_string(&Error);
        OutError = Error != nullptr ? UTF8_TO_TCHAR(Error) : TEXT("Unknown RGL error");
        return false;
    }

    OutVersion = FString::Printf(TEXT("%d.%d.%d"), Major, Minor, Patch);
    return true;
}

FString URGLBlueprintLibrary::GetRGLNativeLibraryPath()
{
    return FRGLUnrealModule::IsAvailable()
        ? FRGLUnrealModule::Get().GetNativeLibraryPath()
        : FString();
}
