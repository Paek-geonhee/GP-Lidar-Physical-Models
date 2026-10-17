#include "RGLUnrealModule.h"

#include "Interfaces/IPluginManager.h"
#include "HAL/PlatformMisc.h"
#include "HAL/PlatformProcess.h"
#include "Misc/Paths.h"
#include "RGLAPI.h"

DEFINE_LOG_CATEGORY_STATIC(LogRGLUnreal, Log, All);

void FRGLUnrealModule::StartupModule()
{
    const TSharedPtr<IPlugin> Plugin = IPluginManager::Get().FindPlugin(TEXT("RGLUnreal"));
    if (!Plugin.IsValid())
    {
        UE_LOG(LogRGLUnreal, Error, TEXT("Unable to locate the RGLUnreal plugin descriptor."));
        return;
    }

    PluginBaseDir = Plugin->GetBaseDir();
    UE_LOG(LogRGLUnreal, Display,
        TEXT("RGL native runtime loading is deferred until PIE/game start so the editor startup Python script can apply the shared ROS 2 environment."));
}

void FRGLUnrealModule::ShutdownModule()
{
    if (NativeLibraryHandle != nullptr)
    {
        rgl_cleanup();
        FPlatformProcess::FreeDllHandle(NativeLibraryHandle);
        NativeLibraryHandle = nullptr;
    }

}

bool FRGLUnrealModule::EnsureNativeLibraryLoaded()
{
    if (NativeLibraryHandle != nullptr)
    {
        return true;
    }

    // The startup Python hook imports the environment produced by
    // Enter-ROS2Environment-Inner.cmd. Unreal maintains its own DLL search cache,
    // so mirror the resulting PATH into FPlatformProcess before loading RGL.
    TArray<FString> EnvironmentPaths;
    FPlatformMisc::GetEnvironmentVariable(TEXT("PATH")).ParseIntoArray(
        EnvironmentPaths, TEXT(";"), true);
    int32 RegisteredRuntimeDirectories = 0;
    for (FString& Directory : EnvironmentPaths)
    {
        Directory.TrimStartAndEndInline();
        Directory.RemoveFromStart(TEXT("\""));
        Directory.RemoveFromEnd(TEXT("\""));
        if (FPaths::DirectoryExists(Directory))
        {
            FPlatformProcess::AddDllDirectory(*Directory);
            ++RegisteredRuntimeDirectories;
        }
    }
    UE_LOG(LogRGLUnreal, Display,
        TEXT("Mirrored %d existing PATH entries into Unreal's DLL search directories before loading RGL."),
        RegisteredRuntimeDirectories);

    const TArray<FString> CandidatePaths = {
        FPaths::Combine(PluginBaseDir, TEXT("Source/ThirdParty/RGL/bin/Win64/RobotecGPULidar.dll")),
        FPaths::Combine(FPlatformProcess::BaseDir(), TEXT("RobotecGPULidar.dll")),
        FPaths::Combine(FPaths::ProjectDir(), TEXT("Binaries/Win64/RobotecGPULidar.dll")),
        FPaths::Combine(PluginBaseDir, TEXT("Binaries/Win64/RobotecGPULidar.dll"))
    };

    for (const FString& CandidatePath : CandidatePaths)
    {
        if (!FPaths::FileExists(CandidatePath))
        {
            continue;
        }
        NativeLibraryPath = FPaths::ConvertRelativePathToFull(CandidatePath);
        NativeLibraryHandle = FPlatformProcess::GetDllHandle(*NativeLibraryPath);
        if (NativeLibraryHandle != nullptr)
        {
            break;
        }
    }

    if (NativeLibraryHandle == nullptr)
    {
        if (!bLoadFailureLogged)
        {
            UE_LOG(LogRGLUnreal, Error,
                TEXT("Failed to load RobotecGPULidar.dll after the editor startup environment script ran. "
                     "Use Scripts/Run-RGLLidarDemo.cmd or inspect LogRGLRuntimeBootstrap."));
            bLoadFailureLogged = true;
        }
        return false;
    }

    int32 Major = 0;
    int32 Minor = 0;
    int32 Patch = 0;
    const rgl_status_t Status = rgl_get_version_info(&Major, &Minor, &Patch);
    if (Status == RGL_SUCCESS)
    {
        UE_LOG(LogRGLUnreal, Log, TEXT("RobotecGPULidar %d.%d.%d loaded on demand from %s"),
            Major, Minor, Patch, *NativeLibraryPath);
    }
    else
    {
        UE_LOG(LogRGLUnreal, Error, TEXT("RobotecGPULidar loaded from %s but its version query failed"),
            *NativeLibraryPath);
    }
    bLoadFailureLogged = false;
    return Status == RGL_SUCCESS;
}

FRGLUnrealModule& FRGLUnrealModule::Get()
{
    return FModuleManager::LoadModuleChecked<FRGLUnrealModule>(TEXT("RGLUnreal"));
}

bool FRGLUnrealModule::IsAvailable()
{
    return FModuleManager::Get().IsModuleLoaded(TEXT("RGLUnreal"));
}

IMPLEMENT_MODULE(FRGLUnrealModule, RGLUnreal)
