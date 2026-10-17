#pragma once

#include "Modules/ModuleManager.h"

class RGLUNREAL_API FRGLUnrealModule final : public IModuleInterface
{
public:
    virtual void StartupModule() override;
    virtual void ShutdownModule() override;

    static FRGLUnrealModule& Get();
    static bool IsAvailable();

    bool IsNativeLibraryLoaded() const { return NativeLibraryHandle != nullptr; }
    bool EnsureNativeLibraryLoaded();
    FString GetNativeLibraryPath() const { return NativeLibraryPath; }

private:
    void* NativeLibraryHandle = nullptr;
    FString NativeLibraryPath;
    FString PluginBaseDir;
    bool bLoadFailureLogged = false;
};
