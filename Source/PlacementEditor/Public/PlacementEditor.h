#pragma once

#include "CoreMinimal.h"
#include "Modules/ModuleManager.h"

class FSlateStyleSet;

class FPlacementEditorModule : public IModuleInterface
{
public:
    virtual void StartupModule() override;
    virtual void ShutdownModule() override;

private:
    void DefineStyle();

    TSharedPtr<FSlateStyleSet> StyleSet;
    
    TArray<FName> RegisteredCategoryNames;
};