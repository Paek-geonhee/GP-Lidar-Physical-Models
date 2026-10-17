#include "FoliageMCPToolset.h"
#include "Modules/ModuleManager.h"
#include "ToolsetRegistry/UToolsetRegistry.h"

class FFoliageMCPToolsetModule : public IModuleInterface
{
public:
    virtual void StartupModule() override
    {
        UToolsetRegistry::RegisterToolsetClass(UFoliageMCPToolset::StaticClass());
    }
    virtual void ShutdownModule() override
    {
        UToolsetRegistry::UnregisterToolsetClass(UFoliageMCPToolset::StaticClass());
    }
};

IMPLEMENT_MODULE(FFoliageMCPToolsetModule, FoliageMCPToolset)
