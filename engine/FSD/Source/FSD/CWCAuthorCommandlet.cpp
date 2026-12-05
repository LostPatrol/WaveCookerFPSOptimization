// Authors local Mod Hub settings and switches Wave Cooker terrain impact systems.
#include "CWCAuthorCommandlet.h"

#include "AssetRegistry/AssetRegistryState.h"
#include "Blueprint/WidgetBlueprintGeneratedClass.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "Blueprint/WidgetTree.h"
#include "Brushes/SlateColorBrush.h"
#include "Components/Border.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/Image.h"
#include "Components/LightComponent.h"
#include "Components/ProgressBar.h"
#include "Components/ScrollBox.h"
#include "Components/SizeBox.h"
#include "Components/Slider.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Engine/Blueprint.h"
#include "Engine/BlueprintGeneratedClass.h"
#include "Engine/StaticMesh.h"
#include "Factories/Factory.h"
#include "GameFramework/Actor.h"
#include "GameFramework/SaveGame.h"
#include "K2Node_CallFunction.h"
#include "K2Node_ClassDynamicCast.h"
#include "K2Node_ComponentBoundEvent.h"
#include "K2Node_CustomEvent.h"
#include "K2Node_DynamicCast.h"
#include "K2Node_Event.h"
#include "K2Node_ExecutionSequence.h"
#include "K2Node_FunctionEntry.h"
#include "K2Node_FunctionResult.h"
#include "K2Node_IfThenElse.h"
#include "K2Node_MakeArray.h"
#include "K2Node_MakeStruct.h"
#include "K2Node_MacroInstance.h"
#include "K2Node_Self.h"
#include "K2Node_VariableGet.h"
#include "K2Node_VariableSet.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetInternationalizationLibrary.h"
#include "Kismet/KismetMathLibrary.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Kismet/KismetStringLibrary.h"
#include "Kismet/KismetTextLibrary.h"
#include "Kismet2/BlueprintEditorUtils.h"
#include "Kismet2/KismetEditorUtilities.h"
#include "Misc/PackageName.h"
#include "Misc/Parse.h"
#include "Modules/ModuleManager.h"
#include "UObject/Package.h"
#include "WidgetBlueprint.h"

IMPLEMENT_PRIMARY_GAME_MODULE(FDefaultGameModuleImpl, FSD, "FSD");

namespace
{
// Private package mount and local SaveGame slot.
constexpr TCHAR Mount[] = TEXT("/Game/WaveCookerFPSOptimization/");
constexpr TCHAR SaveSlot[] = TEXT("Mods/WaveCookerFPSOptimization_v1");
constexpr TCHAR PresetField[] = TEXT("Preset");
constexpr int32 DefaultPreset = 1;
constexpr int32 IntegratedPreset = 5;

// The only stock output property and its two recognized asset families.
constexpr TCHAR TerrainField[] = TEXT("ImpactParticleTerrain");
constexpr TCHAR StockMount[] = TEXT("/Game/WeaponsNTools/MicrowaveGun/Particles/");
constexpr TCHAR StockAsset[] = TEXT("NS_MicrowaveGun_Terrain_Impact_Cheap");
constexpr TCHAR RefreshWeapons[] = TEXT("RefreshWeapons");

// Locates an expected K2 pin by its reflected name.
UEdGraphPin* Pin(UEdGraphNode* Node, const TCHAR* Name)
{
    auto* Found = Node->FindPin(Name);
    checkf(Found, TEXT("Missing pin %s in %s"), Name, *Node->GetName());
    return Found;
}

// Connects pins using the engine's normal graph type checks.
void Wire(UEdGraphPin* From, UEdGraphPin* To)
{
    checkf(GetDefault<UEdGraphSchema_K2>()->TryCreateConnection(From, To), TEXT("Cannot connect %s to %s"),
        *From->PinName.ToString(), *To->PinName.ToString());
}

// Connects an output to one named input.
void Wire(UEdGraphPin* From, UEdGraphNode* To, const TCHAR* Name) { Wire(From, Pin(To, Name)); }

// Adds an authoring node and places it in the editor graph.
template<class T> T* Node(UEdGraph* Graph)
{
    auto* Item = NewObject<T>(Graph);
    Graph->AddNode(Item, false, false);
    Item->CreateNewGuid();
    Item->NodePosX = (Graph->Nodes.Num() % 6) * 340;
    Item->NodePosY = (Graph->Nodes.Num() / 6) * 230;
    return Item;
}

// Adds a call to a reflected engine or generated function.
UK2Node_CallFunction* Call(UEdGraph* Graph, UClass* Class, const TCHAR* Name, UEdGraphPin* Exec = nullptr)
{
    const auto* Function = Class->FindFunctionByName(Name);
    checkf(Function, TEXT("Missing function %s.%s"), *Class->GetName(), Name);
    auto* Item = Node<UK2Node_CallFunction>(Graph);
    Item->SetFromFunction(Function);
    Item->AllocateDefaultPins();
    if (Exec) { Wire(Exec, Item, TEXT("execute")); }
    return Item;
}

// Makes the standard Blueprint object, integer, or struct pin type.
FEdGraphPinType Type(FName Category, UObject* Subtype = nullptr)
{
    FEdGraphPinType Result;
    Result.PinCategory = Category;
    Result.PinSubCategoryObject = Subtype;
    return Result;
}

// Creates a Blueprint from an engine class for this package's own mount.
UBlueprint* MakeBlueprint(UClass* Parent, const TCHAR* Name, EBlueprintType Kind = BPTYPE_Normal)
{
    const auto Path = FString(Mount) + Name;
    auto* Package = CreatePackage(*Path);
    return FKismetEditorUtilities::CreateBlueprint(Parent, Package, Name, Kind, UBlueprint::StaticClass(),
        UBlueprintGeneratedClass::StaticClass(), TEXT("CWCAuthor"));
}

// Saves the generated asset in the existing engine project's content tree.
void Save(UObject* Object)
{
    auto* Package = Object->GetOutermost();
    Package->MarkPackageDirty();
    const auto Path = FPackageName::LongPackageNameToFilename(Package->GetName(), FPackageName::GetAssetPackageExtension());
    check(UPackage::SavePackage(Package, Object, RF_Public | RF_Standalone, *Path));
}



// Compiles a graph before exposing its generated class to callers.
UClass* Compile(UBlueprint* Blueprint)
{
    FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(Blueprint);
    FKismetEditorUtilities::CompileBlueprint(Blueprint);
    checkf(Blueprint->Status != BS_Error && Blueprint->GeneratedClass, TEXT("Compile failed for %s"), *Blueprint->GetName());
    return Blueprint->GeneratedClass;
}

// Adds one typed member with a cookable default value.
void Member(UBlueprint* Blueprint, const TCHAR* Name, const FEdGraphPinType& PinType, const TCHAR* Default = TEXT(""))
{
    if (FBlueprintEditorUtils::FindNewVariableIndex(Blueprint, Name) == INDEX_NONE)
    {
        check(FBlueprintEditorUtils::AddMemberVariable(Blueprint, Name, PinType, Default));
    }
}

// Starts an independently callable Blueprint function graph.
UK2Node_FunctionEntry* Function(UBlueprint* Blueprint, const TCHAR* Name)
{
    auto* Graph = FBlueprintEditorUtils::CreateNewGraph(Blueprint, Name, UEdGraph::StaticClass(), UEdGraphSchema_K2::StaticClass());
    FBlueprintEditorUtils::AddFunctionGraph(Blueprint, Graph, true, static_cast<UClass*>(nullptr));
    TArray<UK2Node_FunctionEntry*> Entries;
    Graph->GetNodesOfClass(Entries);
    check(Entries.Num() == 1);
    return Entries[0];
}

// Creates a reflected event override on a Blueprint graph.
UK2Node_Event* Event(UEdGraph* Graph, UClass* Owner, const TCHAR* Name)
{
    auto* Item = Node<UK2Node_Event>(Graph);
    Item->EventReference.SetExternalMember(Name, Owner);
    Item->bOverrideFunction = true;
    Item->AllocateDefaultPins();
    return Item;
}

// Runs a locally spawned actor's normal startup event.
UK2Node_Event* BeginPlay(UEdGraph* Graph) { return Event(Graph, AActor::StaticClass(), TEXT("ReceiveBeginPlay")); }

// Returns the Blueprint's current actor, widget, or object.
UEdGraphPin* Self(UEdGraph* Graph)
{
    auto* Item = Node<UK2Node_Self>(Graph);
    Item->AllocateDefaultPins();
    return Pin(Item, TEXT("self"));
}

// Uses a typed cast without adding an execution branch.
UEdGraphPin* Cast(UEdGraph* Graph, UEdGraphPin* Object, UClass* Class)
{
    auto* Item = Node<UK2Node_DynamicCast>(Graph);
    Item->TargetType = Class;
    Item->SetPurity(true);
    Item->AllocateDefaultPins();
    Wire(Object, Item->GetCastSourcePin());
    return Item->GetCastResultPin();
}

// Reads a local member or a field on a typed target.
UEdGraphPin* Read(UEdGraph* Graph, const TCHAR* Name, UClass* Class = nullptr, UEdGraphPin* Target = nullptr)
{
    auto* Item = Node<UK2Node_VariableGet>(Graph);
    if (Class) { Item->VariableReference.SetExternalMember(Name, Class); }
    else { Item->VariableReference.SetSelfMember(Name); }
    Item->AllocateDefaultPins();
    if (Target) { Wire(Target, Item, TEXT("self")); }
    return Pin(Item, Name);
}

// Writes one local or external Blueprint field.
UEdGraphPin* Write(UEdGraph* Graph, UEdGraphPin* Exec, const TCHAR* Name, UEdGraphPin* Value,
    UClass* Class = nullptr, UEdGraphPin* Target = nullptr)
{
    auto* Item = Node<UK2Node_VariableSet>(Graph);
    if (Class) { Item->VariableReference.SetExternalMember(Name, Class); }
    else { Item->VariableReference.SetSelfMember(Name); }
    Item->AllocateDefaultPins();
    Wire(Exec, Item, TEXT("execute"));
    Wire(Value, Item, Name);
    if (Target) { Wire(Target, Item, TEXT("self")); }
    return Pin(Item, TEXT("then"));
}

// Branches on a completed pure expression.
UK2Node_IfThenElse* Branch(UEdGraph* Graph, UEdGraphPin* Exec, UEdGraphPin* Condition)
{
    auto* Item = Node<UK2Node_IfThenElse>(Graph);
    Item->AllocateDefaultPins();
    Wire(Exec, Item, TEXT("execute"));
    Wire(Condition, Item, TEXT("Condition"));
    return Item;
}

// Tests a World-owned actor or local SaveGame object.
UEdGraphPin* Valid(UEdGraph* Graph, UEdGraphPin* Object)
{
    auto* Item = Call(Graph, UKismetSystemLibrary::StaticClass(), TEXT("IsValid"));
    Wire(Object, Item, TEXT("Object"));
    return Pin(Item, TEXT("ReturnValue"));
}

// Names the source asset for preset zero and each owned cooked Niagara variant.
FString ImpactName(int32 Mode, bool Sinus)
{
    if (!Mode) { return FString(StockAsset) + (Sinus ? TEXT("_Sinusoidal") : TEXT("")); }
    // Keep the digit in a word so Unreal and the package writer agree on the FName number.
    return FString::Printf(TEXT("NS_CWC_%s_Preset%d"), Sinus ? TEXT("S") : TEXT("T"), Mode);
}

// Creates a typed import. The packer uses game assets in place of editor placeholders.
UNiagaraSystem* ImpactImport(int32 Mode, bool Sinus)
{
    const auto Name = ImpactName(Mode, Sinus);
    auto* Package = CreatePackage(*((Mode ? FString(Mount) : FString(StockMount)) + Name));
    if (auto* Existing = FindObject<UNiagaraSystem>(Package, *Name)) { return Existing; }
    auto* FactoryClass = LoadClass<UFactory>(nullptr, TEXT("/Script/NiagaraEditor.NiagaraSystemFactoryNew"));
    check(FactoryClass);
    auto* Factory = NewObject<UFactory>(GetTransientPackage(), FactoryClass);
    auto* System = CastChecked<UNiagaraSystem>(Factory->FactoryCreateNew(UNiagaraSystem::StaticClass(),
        Package, *Name, RF_Public | RF_Standalone, nullptr, GWarn));
    System->WaitForCompilationComplete();
    Save(System);
    return System;
}

// Tests the requested integer preset before placing a typed Niagara reference.
UEdGraphPin* ComparePreset(UEdGraph* Graph, UEdGraphPin* Preset, const TCHAR* Comparator, int32 Index)
{
    auto* Equal = Call(Graph, UKismetMathLibrary::StaticClass(), Comparator);
    Wire(Preset, Equal, TEXT("A"));
    Pin(Equal, TEXT("B"))->DefaultValue = FString::FromInt(Index);
    return Pin(Equal, TEXT("ReturnValue"));
}

// Recognizes stock assets and the private namespace of each optimized effect family.
UEdGraphPin* OwnImpact(UEdGraph* Graph, UEdGraphPin* Path, bool Sinus)
{
    auto* Exact = Call(Graph, UKismetStringLibrary::StaticClass(), TEXT("EqualEqual_StrStr"));
    const auto Original = ImpactName(0, Sinus);
    Wire(Path, Exact, TEXT("A"));
    Pin(Exact, TEXT("B"))->DefaultValue = FString(StockMount) + Original + TEXT(".") + Original;
    auto* Prefix = Call(Graph, UKismetStringLibrary::StaticClass(), TEXT("StartsWith"));
    Wire(Path, Prefix, TEXT("SourceString"));
    Pin(Prefix, TEXT("InPrefix"))->DefaultValue = FString(Mount) + (Sinus ? TEXT("NS_CWC_S_") : TEXT("NS_CWC_T_"));
    auto* Either = Call(Graph, UKismetMathLibrary::StaticClass(), TEXT("BooleanOR"));
    Wire(Pin(Exact, TEXT("ReturnValue")), Either, TEXT("A"));
    Wire(Pin(Prefix, TEXT("ReturnValue")), Either, TEXT("B"));
    return Pin(Either, TEXT("ReturnValue"));
}

// Replaces a recognized terrain system only when the local choice differs.
void SetImpact(UEdGraph* Graph, UEdGraphPin* Exec, UEdGraphPin* Weapon, UEdGraphPin* Current, UNiagaraSystem* Desired)
{
    auto* Changed = Call(Graph, UKismetMathLibrary::StaticClass(), TEXT("NotEqual_ObjectObject"));
    Wire(Current, Changed, TEXT("A"));
    Pin(Changed, TEXT("B"))->DefaultObject = Desired;
    auto* Apply = Branch(Graph, Exec, Pin(Changed, TEXT("ReturnValue")));
    auto* Setter = Node<UK2Node_VariableSet>(Graph);
    Setter->VariableReference.SetExternalMember(TerrainField, AMicrowaveWeapon::StaticClass());
    Setter->AllocateDefaultPins();
    Wire(Pin(Apply, TEXT("then")), Setter, TEXT("execute"));
    Wire(Weapon, Setter, TEXT("self"));
    Pin(Setter, TerrainField)->DefaultObject = Desired;
}

// Scans existing weapon instances after a selection and discovers later spawns.
void BuildRefreshWeapons(UBlueprint* Blueprint)
{
    auto* Entry = Function(Blueprint, RefreshWeapons);
    auto* Graph = Entry->GetGraph();
    auto* Find = Call(Graph, UGameplayStatics::StaticClass(), TEXT("GetAllActorsOfClass"), Pin(Entry, TEXT("then")));
    Pin(Find, TEXT("ActorClass"))->DefaultObject = AMicrowaveWeapon::StaticClass();
    auto* Macro = LoadObject<UEdGraph>(nullptr, TEXT("/Engine/EditorBlueprintResources/StandardMacros.StandardMacros:ForEachLoop"));
    check(Macro);
    auto* Loop = Node<UK2Node_MacroInstance>(Graph);
    Loop->SetMacroGraph(Macro);
    Loop->AllocateDefaultPins();
    Wire(Pin(Find, TEXT("then")), Loop, TEXT("Exec"));
    Wire(Pin(Find, TEXT("OutActors")), Loop, TEXT("Array"));
    auto* Weapon = Cast(Graph, Pin(Loop, TEXT("Array Element")), AMicrowaveWeapon::StaticClass());
    auto* Equipped = Branch(Graph, Pin(Loop, TEXT("LoopBody")), Valid(Graph, Weapon));
    auto* Current = Read(Graph, TerrainField, AMicrowaveWeapon::StaticClass(), Weapon);
    auto* Path = Call(Graph, UKismetSystemLibrary::StaticClass(), TEXT("GetPathName"));
    Wire(Current, Path, TEXT("Object"));
    auto* Sinus = Branch(Graph, Pin(Equipped, TEXT("then")), OwnImpact(Graph, Pin(Path, TEXT("ReturnValue")), true));
    auto* Normal = Branch(Graph, Pin(Sinus, TEXT("else")), OwnImpact(Graph, Pin(Path, TEXT("ReturnValue")), false));
    for (bool IsSinus : {true, false})
    {
        auto* Next = Pin(IsSinus ? Sinus : Normal, TEXT("then"));
        for (int32 Mode = 0; Mode < IntegratedPreset; ++Mode)
        {
            auto* Match = Branch(Graph, Next, ComparePreset(Graph, Read(Graph, PresetField), TEXT("EqualEqual_IntInt"), Mode));
            SetImpact(Graph, Pin(Match, TEXT("then")), Weapon, Current, ImpactImport(Mode, IsSinus));
            Next = Pin(Match, TEXT("else"));
        }
        SetImpact(Graph, Next, Weapon, Current, ImpactImport(IntegratedPreset, IsSinus));
    }
}

// Loads the local choice, then polls for weapons spawned or reconfigured by the game.
UClass* SettingsActor(UClass* SaveClass)
{
    auto* Blueprint = MakeBlueprint(AActor::StaticClass(), TEXT("BP_CWCSettings"));
    Member(Blueprint, PresetField, Type(UEdGraphSchema_K2::PC_Int), *FString::FromInt(DefaultPreset));
    Compile(Blueprint);
    BuildRefreshWeapons(Blueprint);
    Compile(Blueprint);
    auto* Graph = Blueprint->UbergraphPages[0];
    auto* Startup = Node<UK2Node_ExecutionSequence>(Graph);
    Startup->AllocateDefaultPins();
    Wire(Pin(BeginPlay(Graph), TEXT("then")), Startup, TEXT("execute"));
    auto* Exists = Call(Graph, UGameplayStatics::StaticClass(), TEXT("DoesSaveGameExist"), Pin(Startup, TEXT("then_0")));
    Pin(Exists, TEXT("SlotName"))->DefaultValue = SaveSlot;
    auto* HasFile = Branch(Graph, Pin(Exists, TEXT("then")), Pin(Exists, TEXT("ReturnValue")));
    auto* Load = Call(Graph, UGameplayStatics::StaticClass(), TEXT("LoadGameFromSlot"), Pin(HasFile, TEXT("then")));
    Pin(Load, TEXT("SlotName"))->DefaultValue = SaveSlot;
    auto* Settings = Cast(Graph, Pin(Load, TEXT("ReturnValue")), SaveClass);
    auto* IsReady = Branch(Graph, Pin(Load, TEXT("then")), Valid(Graph, Settings));
    auto* Clamp = Call(Graph, UKismetMathLibrary::StaticClass(), TEXT("Clamp"));
    Wire(Read(Graph, PresetField, SaveClass, Settings), Clamp, TEXT("Value"));
    Pin(Clamp, TEXT("Max"))->DefaultValue = FString::FromInt(IntegratedPreset);
    Write(Graph, Pin(IsReady, TEXT("then")), PresetField, Pin(Clamp, TEXT("ReturnValue")));
    auto* Apply = Call(Graph, Blueprint->GeneratedClass, RefreshWeapons, Pin(Startup, TEXT("then_1")));
    auto* Poll = Call(Graph, UKismetSystemLibrary::StaticClass(), TEXT("K2_SetTimer"), Pin(Apply, TEXT("then")));
    Wire(Self(Graph), Poll, TEXT("Object"));
    Pin(Poll, TEXT("FunctionName"))->DefaultValue = RefreshWeapons;
    Pin(Poll, TEXT("Time"))->DefaultValue = TEXT("0.25");
    Pin(Poll, TEXT("bLooping"))->DefaultValue = TEXT("true");
    auto* Class = Compile(Blueprint);
    Save(Blueprint);
    return Class;
}

// Connects the outgoing value of the local-world settings resolver.
void SettingsResult(UK2Node_FunctionResult* Item, UEdGraphPin* Exec, UEdGraphPin* Value)
{
    Wire(Exec, Item, TEXT("execute"));
    Wire(Value, Item, TEXT("Settings"));
}

// Caches the preference on a nonreplicated actor in the local world.
void BuildFindSettings(UBlueprint* Library, UClass* SettingsClass)
{
    auto* Entry = Function(Library, TEXT("FindSettings"));
    auto* Graph = Entry->GetGraph();
    auto* Context = Entry->CreateUserDefinedPin(TEXT("Context"), Type(UEdGraphSchema_K2::PC_Object, UObject::StaticClass()), EGPD_Output);
    auto* Find = Call(Graph, UGameplayStatics::StaticClass(), TEXT("GetActorOfClass"), Pin(Entry, TEXT("then")));
    Wire(Context, Find, TEXT("WorldContextObject"));
    Pin(Find, TEXT("ActorClass"))->DefaultObject = SettingsClass;
    auto* Existing = Cast(Graph, Pin(Find, TEXT("ReturnValue")), SettingsClass);
    auto* HasActor = Branch(Graph, Pin(Find, TEXT("then")), Valid(Graph, Existing));
    auto* Result = FBlueprintEditorUtils::FindOrCreateFunctionResultNode(Entry);
    Result->CreateUserDefinedPin(TEXT("Settings"), Type(UEdGraphSchema_K2::PC_Object, SettingsClass), EGPD_Input);
    SettingsResult(Result, Pin(HasActor, TEXT("then")), Existing);

    auto* Spawn = Call(Graph, UGameplayStatics::StaticClass(), TEXT("BeginDeferredActorSpawnFromClass"), Pin(HasActor, TEXT("else")));
    Wire(Context, Spawn, TEXT("WorldContextObject"));
    Pin(Spawn, TEXT("ActorClass"))->DefaultObject = SettingsClass;
    Pin(Spawn, TEXT("CollisionHandlingOverride"))->DefaultValue = TEXT("AlwaysSpawn");
    auto* Transform = Call(Graph, UKismetMathLibrary::StaticClass(), TEXT("MakeTransform"));
    Wire(Pin(Transform, TEXT("ReturnValue")), Spawn, TEXT("SpawnTransform"));
    auto* Finish = Call(Graph, UGameplayStatics::StaticClass(), TEXT("FinishSpawningActor"), Pin(Spawn, TEXT("then")));
    Wire(Pin(Spawn, TEXT("ReturnValue")), Finish, TEXT("Actor"));
    Wire(Pin(Transform, TEXT("ReturnValue")), Finish, TEXT("SpawnTransform"));
    auto* SpawnResult = Node<UK2Node_FunctionResult>(Graph);
    SpawnResult->FunctionReference = Result->FunctionReference;
    SpawnResult->AllocateDefaultPins();
    if (!SpawnResult->FindPin(TEXT("Settings")))
    {
        SpawnResult->CreateUserDefinedPin(TEXT("Settings"), Type(UEdGraphSchema_K2::PC_Object, SettingsClass), EGPD_Input);
    }
    SettingsResult(SpawnResult, Pin(Finish, TEXT("then")), Cast(Graph, Pin(Finish, TEXT("ReturnValue")), SettingsClass));
}

#include "CWCModHub.inl"
}

// Compiles local settings and menu assets or emits their loader registry.
int32 UCWCAuthorCommandlet::Main(const FString& Params)
{
    FString RegistryInput;
    FString RegistryOutput;
    if (FParse::Value(*Params, TEXT("RegistryInput="), RegistryInput)
        && FParse::Value(*Params, TEXT("RegistryOutput="), RegistryOutput))
    {
        return WriteRegistry(RegistryInput, RegistryOutput) ? 0 : 1;
    }
    auto* SaveGame = MakeBlueprint(USaveGame::StaticClass(), TEXT("SG_CWCSettings"));
    Member(SaveGame, PresetField, Type(UEdGraphSchema_K2::PC_Int), *FString::FromInt(DefaultPreset));
    auto* SaveClass = Compile(SaveGame);
    Save(SaveGame);
    auto* SettingsClass = SettingsActor(SaveClass);
    auto* Library = MakeBlueprint(UBlueprintFunctionLibrary::StaticClass(), TEXT("BPL_CWCRuntime"), BPTYPE_FunctionLibrary);
    BuildFindSettings(Library, SettingsClass);
    auto* LibraryClass = Compile(Library);
    Save(Library);
    BuildHub(LibraryClass, SettingsClass, SaveClass);
    UE_LOG(LogTemp, Display, TEXT("CWC_ASSETS_GENERATED"));
    return 0;
}
