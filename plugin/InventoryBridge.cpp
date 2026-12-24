#include <Windows.h>
#include <winhttp.h>
#include <algorithm>
#include <cstddef>
#include <cctype>
#include <cstdint>
#include <cstring>
#include <cmath>
#include <string>
#include <unordered_map>
#include <vector>

#pragma comment(lib, "winhttp.lib")

namespace {
constexpr std::uint32_t kRuntime111240 = 0x010B0F00;
constexpr std::uint32_t kTaskInterface = 5;
constexpr std::uintptr_t kPlayerGlobal = 0x032DD370;
constexpr std::uintptr_t kUiGlobal = 0x030E8930;
constexpr std::uintptr_t kLookupRefByHandle = 0x002A0860;
constexpr std::uintptr_t kLookupFormById = 0x00311B80;
constexpr std::uintptr_t kDataHandlerGlobal = 0x030E7100;
constexpr std::size_t kReferenceInventoryOffset = 0xF8;
constexpr std::size_t kInventoryItemsOffset = 0x58;
constexpr std::size_t kDataHandlerQuestsOffset = 0x7E8;
constexpr std::size_t kPlayerObjectivesOffset = 0x7D8;
constexpr std::size_t kReferenceBaseFormOffset = 0xE0;
constexpr std::size_t kFormTypeOffset = 0x1A;
constexpr std::size_t kContainerRefOffset = 0x428;
constexpr std::size_t kMenuNameOffset = 0x50;
constexpr std::size_t kUiMenuStackOffset = 0x190;

struct PluginInfo {
    std::uint32_t infoVersion;
    const char* name;
    std::uint32_t version;
};

struct F4SEInterface {
    std::uint32_t f4seVersion;
    std::uint32_t runtimeVersion;
    std::uint32_t editorVersion;
    std::uint32_t isEditor;
    void* (*QueryInterface)(std::uint32_t);
    std::uint32_t (*GetPluginHandle)();
    std::uint32_t (*GetReleaseIndex)();
    const PluginInfo* (*GetPluginInfo)(const char*);
    const char* (*GetSaveFolderName)();
};

struct TaskDelegate {
    virtual ~TaskDelegate() = default;
    virtual void Run() = 0;
};

struct TaskInterface {
    std::uint32_t interfaceVersion;
    void (*AddTask)(TaskDelegate*);
    void (*AddUITask)(TaskDelegate*);
    void (*AddTaskPermanent)(TaskDelegate*);
};

struct ArrayView {
    void* data;
    std::uint32_t capacity;
    std::uint32_t pad0C;
    std::uint32_t count;
    std::uint32_t pad14;
};

struct InventoryStack {
    void* vtable;
    std::uint32_t refCount;
    std::uint32_t pad0C;
    InventoryStack* next;
    void* extraData;
    std::int32_t count;
    std::uint16_t flags;
};
static_assert(offsetof(InventoryStack, flags) == 0x24);

struct InventoryItem {
    void* form;
    InventoryStack* stacks;
};

struct FixedStringEntry {
    FixedStringEntry* next;
    std::uint32_t state;
    std::uint32_t length;
    FixedStringEntry* externalData;
    char text[1];
};

struct FixedStringRef { FixedStringEntry* data; };

struct RefPointer { void* object; };

// Mirrors F4SE's ActorValueOwner interface so the compiler performs the
// virtual dispatch using the SDK method order instead of hand-picked slots.
struct ActorValueOwnerView {
    virtual ~ActorValueOwnerView() = 0;
    virtual float GetValue(void* actorValueInfo) = 0;
    virtual float GetMaximum(void* actorValueInfo) = 0;
    virtual float GetBase(void* actorValueInfo) = 0;
    virtual void SetBase(void* actorValueInfo, float value) = 0;
    virtual void ModBase(void* actorValueInfo, float value) = 0;
    virtual void Mod(std::uint32_t unk, void* actorValueInfo, float value) = 0;
    virtual float GetMod(std::uint32_t unk, void* actorValueInfo) = 0;
    virtual void Unk08(void* actorValueInfo, float value) = 0;
    virtual void Unk09(void* actorValueInfo, float value) = 0;
    virtual void Unk0A() = 0;
};

struct ItemRow {
    std::string name;
    std::int32_t count;
    std::string type;
    float weight = -1.0f;
    std::int32_t value = -1;
    std::int32_t armorRating = -1;
    std::int32_t weaponDamage = -1;
    std::string ammo;
    std::int32_t ammoCapacity = -1;
    float fireRate = -1.0f;
    float weaponRange = -1.0f;
    std::int32_t weaponAccuracy = -1;
    std::vector<std::string> resistances;
    std::vector<std::string> mods;
};

struct ActiveAidEffectRow {
    char name[128];
    float remaining;
    float duration;
};

struct EquipmentRow {
    std::string name;
    std::string type;
    std::vector<std::string> bodyParts;
    std::int32_t armorRating = -1;
    std::int32_t weaponDamage = -1;
    float weight = -1.0f;
    std::int32_t value = -1;
    std::string ammo;
    std::int32_t ammoCapacity = -1;
    float fireRate = -1.0f;
    float weaponRange = -1.0f;
    std::int32_t weaponAccuracy = -1;
    std::vector<std::string> resistances;
    std::vector<std::string> mods;
};

struct AttributeRow {
    std::string name;
    float value = -1.0f;
};

struct QuestRow {
    std::string name;
    std::vector<std::string> objectives;
};

struct PerkRow {
    std::string name;
    std::string special;
    std::string description;
    std::int32_t rank = 0;
};

struct PlayerObjectiveData {
    void* objective;
    std::uint32_t instance;
    std::uint32_t number;
};
static_assert(sizeof(PlayerObjectiveData) == 0x10);

struct PerkRankData {
    void* perk;
    std::int8_t currentRank;
    std::uint8_t pad09[7];
};
static_assert(sizeof(PerkRankData) == 0x10);

struct ReadDiagnostics {
    std::uint32_t baseFormId = 0;
    std::uint32_t baseFormType = 0;
    std::uint32_t perkArrayOffset = 0;
    std::uint32_t perkArrayCount = 0;
    std::uint32_t validPerkForms = 0;
    std::uint32_t categorizedPerks = 0;
    std::uint32_t objectiveArrayCount = 0;
    std::uint32_t objectiveTextCount = 0;
};

struct EngineString {
    char* data;
    std::uint16_t length;
    std::uint16_t capacity;
    std::uint32_t pad;
};

struct DamageTypeValue {
    void* damageType;
    std::uint32_t value;
};
static_assert(sizeof(DamageTypeValue) == 0x10);

const char* FormName(void* form);

std::uint32_t FormId(void* form) {
    return form ? *reinterpret_cast<std::uint32_t*>(static_cast<std::uint8_t*>(form) + 0x14) : 0;
}

bool SafeReadFixedString(const void* field, char* out, std::size_t capacity) noexcept {
    if (!field || !out || capacity < 2) return false;
    __try {
        auto* entry = *reinterpret_cast<FixedStringEntry* const*>(field);
        if (!entry) return false;
        if (entry->state & 0x4000) entry = entry->externalData;
        if (!entry || (entry->state & 0x8000) || entry->length == 0 || entry->length >= capacity) return false;
        std::memcpy(out, entry->text, entry->length);
        out[entry->length] = '\0';
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}

bool SafeGetPlayerPerkRankArray(void* player, PerkRankData** entries, std::uint32_t* count, ReadDiagnostics* diagnostics) noexcept {
    if (!player || !entries || !count) return false;
    __try {
        auto* baseForm = *reinterpret_cast<void**>(static_cast<std::uint8_t*>(player) + kReferenceBaseFormOffset);
        if (!baseForm) return false;
        if (diagnostics) {
            diagnostics->baseFormId = *reinterpret_cast<std::uint32_t*>(static_cast<std::uint8_t*>(baseForm) + 0x14);
            diagnostics->baseFormType = *reinterpret_cast<std::uint8_t*>(static_cast<std::uint8_t*>(baseForm) + kFormTypeOffset);
        }
        const std::size_t candidates[] = {0x138, 0x188};
        std::uint32_t bestValid = 0;
        for (const auto offset : candidates) {
            auto* component = static_cast<std::uint8_t*>(baseForm) + offset;
            auto* rows = *reinterpret_cast<PerkRankData**>(component + 0x08);
            const auto size = *reinterpret_cast<std::uint32_t*>(component + 0x10);
            if (!rows || size == 0 || size > 512) continue;
            std::uint32_t valid = 0;
            for (std::uint32_t i = 0; i < size; ++i) {
                void* perk = rows[i].perk;
                if (perk && *reinterpret_cast<std::uint8_t*>(static_cast<std::uint8_t*>(perk) + kFormTypeOffset) == 95 && rows[i].currentRank >= 0 && rows[i].currentRank <= 10) ++valid;
            }
            if (diagnostics && valid > diagnostics->validPerkForms) {
                diagnostics->perkArrayOffset = static_cast<std::uint32_t>(offset);
                diagnostics->perkArrayCount = size;
                diagnostics->validPerkForms = valid;
            }
            if (valid && valid >= bestValid) {
                bestValid = valid;
                *entries = rows;
                *count = size;
            }
        }
        return bestValid > 0;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}

bool SafeGetPlayerObjectives(void* player, PlayerObjectiveData** entries, std::uint32_t* count, ReadDiagnostics* diagnostics) noexcept {
    if (!player || !entries || !count) return false;
    __try {
        auto* array = reinterpret_cast<ArrayView*>(static_cast<std::uint8_t*>(player) + kPlayerObjectivesOffset);
        if (!array->data || array->count == 0 || array->count > 2048) return false;
        *entries = static_cast<PlayerObjectiveData*>(array->data);
        *count = array->count;
        if (diagnostics) diagnostics->objectiveArrayCount = array->count;
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}

bool SafeReadObjective(void* objective, void** quest, char* text, std::size_t textCapacity) noexcept {
    if (!objective || !quest || !text || textCapacity < 2) return false;
    __try {
        *quest = *reinterpret_cast<void**>(static_cast<std::uint8_t*>(objective) + 0x08);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
    return *quest && SafeReadFixedString(objective, text, textCapacity);
}

bool SafeGetFormDescription(std::uintptr_t base, void* form, EngineString* output) noexcept {
    if (!base || !form || !output) return false;
    __try {
        using GetDescription = void(__fastcall*)(void*, EngineString*, void*);
        auto getDescription = reinterpret_cast<GetDescription>(base + 0x0030EA10);
        getDescription(reinterpret_cast<std::uint8_t*>(form) + 0x30, output, nullptr);
        return output->data && output->length > 0 && output->length <= 2048;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}

void FreeEngineString(std::uintptr_t base, char* data) noexcept {
    if (!base || !data) return;
    __try {
        auto** heapAddress = reinterpret_cast<void**>(base + 0x03E74AB0);
        auto* heap = heapAddress ? *heapAddress : nullptr;
        if (heap) {
            using HeapFree = void(__fastcall*)(void*, void*, bool);
            reinterpret_cast<HeapFree>(base + 0x01658240)(heap, data, false);
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {
    }
}

std::string FormDescription(std::uintptr_t base, void* form) {
    EngineString output{};
    const bool succeeded = SafeGetFormDescription(base, form, &output);
    std::string result;
    if (succeeded) result.assign(output.data, output.length);
    if (output.data) {
        FreeEngineString(base, output.data);
    }
    return result;
}

std::string SpecialForPerk(void* perk) {
    if (!perk) return {};
    static const struct { std::uint32_t id; const char* name; } stats[] = {
        {0x000002C2, "Fuerza"}, {0x000002C3, "Percepción"}, {0x000002C4, "Resistencia"},
        {0x000002C5, "Carisma"}, {0x000002C6, "Inteligencia"}, {0x000002C7, "Agilidad"}, {0x000002C8, "Suerte"}
    };
    auto* condition = *reinterpret_cast<void**>(static_cast<std::uint8_t*>(perk) + 0x60);
    for (std::uint32_t i = 0; condition && i < 96; ++i) {
        const auto functionId = *reinterpret_cast<std::uint16_t*>(static_cast<std::uint8_t*>(condition) + 0x18);
        auto* parameterForm = *reinterpret_cast<void**>(static_cast<std::uint8_t*>(condition) + 0x20);
        if ((functionId == 14 || functionId == 277) && parameterForm) {
            const std::uint32_t id = FormId(parameterForm);
            for (const auto& stat : stats) if (id == stat.id) return stat.name;
        }
        condition = *reinterpret_cast<void**>(condition);
    }
    return {};
}

std::vector<PerkRow> ReadPlayerPerks(std::uintptr_t base, void* player, ReadDiagnostics* diagnostics) {
    std::vector<PerkRow> result;
    if (!base || !player) return result;
    PerkRankData* entries = nullptr;
    std::uint32_t count = 0;
    if (!SafeGetPlayerPerkRankArray(player, &entries, &count, diagnostics)) return result;
    for (std::uint32_t i = 0; i < count; ++i) {
        void* perk = entries[i].perk;
        if (!perk || *reinterpret_cast<std::uint8_t*>(static_cast<std::uint8_t*>(perk) + kFormTypeOffset) != 95) continue;
        const char* rawName = FormName(perk);
        const std::string special = SpecialForPerk(perk);
        if (!rawName || !*rawName || special.empty()) continue;
        if (diagnostics) ++diagnostics->categorizedPerks;
        const auto rank = static_cast<std::int32_t>(entries[i].currentRank);
        result.push_back({rawName, special, FormDescription(base, perk), rank});
        if (result.size() >= 128) break;
    }
    return result;
}

std::unordered_map<void*, std::vector<std::string>> ReadPlayerObjectives(void* player, ReadDiagnostics* diagnostics) {
    std::unordered_map<void*, std::vector<std::string>> result;
    if (!player) return result;
    PlayerObjectiveData* rows = nullptr;
    std::uint32_t count = 0;
    if (!SafeGetPlayerObjectives(player, &rows, &count, diagnostics)) return result;
    for (std::uint32_t i = 0; i < count; ++i) {
        void* quest = nullptr;
        char objectiveText[512]{};
        if (!SafeReadObjective(rows[i].objective, &quest, objectiveText, sizeof(objectiveText))) continue;
        if (diagnostics) ++diagnostics->objectiveTextCount;
        std::string text(objectiveText);
        auto& questObjectives = result[quest];
        if (questObjectives.size() < 32 && std::find(questObjectives.begin(), questObjectives.end(), text) == questObjectives.end()) {
            questObjectives.push_back(std::move(text));
        }
    }
    return result;
}

bool SafeReadPlayerHealth(std::uintptr_t base, void* player, float* current, float* maximum) noexcept {
    if (!base || !player || !current || !maximum) return false;
    __try {
        using LookupForm = void* (__fastcall*)(std::uint32_t);
        auto lookupForm = reinterpret_cast<LookupForm>(base + kLookupFormById);
        void* healthAv = lookupForm(0x000002D4);
        if (!healthAv || *reinterpret_cast<std::uint8_t*>(reinterpret_cast<std::uint8_t*>(healthAv) + kFormTypeOffset) != 98) return false;
        auto* owner = reinterpret_cast<ActorValueOwnerView*>(reinterpret_cast<std::uint8_t*>(player) + 0x58);
        const float value = owner->GetValue(healthAv);
        const float maxValue = owner->GetMaximum(healthAv);
        if (value < 0.0f || value > 100000.0f || maxValue <= 0.0f || maxValue > 100000.0f) return false;
        *current = value;
        *maximum = maxValue;
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}

bool SafeReadPlayerRadiation(std::uintptr_t base, void* player, float* radiation) noexcept {
    if (!base || !player || !radiation) return false;
    __try {
        using LookupForm = void* (__fastcall*)(std::uint32_t);
        auto lookupForm = reinterpret_cast<LookupForm>(base + kLookupFormById);
        void* radiationAv = lookupForm(0x000002E1);
        if (!radiationAv || *reinterpret_cast<std::uint8_t*>(reinterpret_cast<std::uint8_t*>(radiationAv) + kFormTypeOffset) != 98) return false;
        auto* owner = reinterpret_cast<ActorValueOwnerView*>(reinterpret_cast<std::uint8_t*>(player) + 0x58);
        const float value = owner->GetValue(radiationAv);
        if (value < 0.0f || value > 100000.0f) return false;
        *radiation = value;
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}

bool SafeReadPlayerActorValue(std::uintptr_t base, void* player, std::uint32_t formId, float* current, float* maximum = nullptr) noexcept {
    if (!base || !player || !current) return false;
    __try {
        using LookupForm = void* (__fastcall*)(std::uint32_t);
        auto lookupForm = reinterpret_cast<LookupForm>(base + kLookupFormById);
        void* actorValue = lookupForm(formId);
        if (!actorValue || *reinterpret_cast<std::uint8_t*>(reinterpret_cast<std::uint8_t*>(actorValue) + kFormTypeOffset) != 98) return false;
        auto* owner = reinterpret_cast<ActorValueOwnerView*>(reinterpret_cast<std::uint8_t*>(player) + 0x58);
        const float value = owner->GetValue(actorValue);
        const float maxValue = maximum ? owner->GetMaximum(actorValue) : 0.0f;
        if (!std::isfinite(value) || std::fabs(value) > 1000000.0f) return false;
        if (maximum && (!std::isfinite(maxValue) || maxValue < 0.0f || maxValue > 1000000.0f)) return false;
        *current = value;
        if (maximum) *maximum = maxValue;
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}

bool SafeReadPlayerCarryWeight(std::uintptr_t base, void* player, float* current, float* capacity) noexcept {
    if (!base || !player || !current || !capacity) return false;
    __try {
        using GetWeight = float (__fastcall*)(void*);
        const float inventoryWeight = reinterpret_cast<GetWeight>(base + 0x00507DA0)(player);
        const float carryCapacity = reinterpret_cast<GetWeight>(base + 0x00C71050)(player);
        if (!std::isfinite(inventoryWeight) || !std::isfinite(carryCapacity) || inventoryWeight < 0.0f || inventoryWeight > 100000.0f || carryCapacity <= 0.0f || carryCapacity > 100000.0f) return false;
        *current = inventoryWeight;
        *capacity = carryCapacity;
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}

bool SafeReadPlayerLimbCondition(std::uintptr_t base, void* player, std::uint32_t formId, float* condition) noexcept {
    if (!base || !player || !condition) return false;
    __try {
        using LookupForm = void* (__fastcall*)(std::uint32_t);
        auto lookupForm = reinterpret_cast<LookupForm>(base + kLookupFormById);
        void* actorValue = lookupForm(formId);
        if (!actorValue || *reinterpret_cast<std::uint8_t*>(reinterpret_cast<std::uint8_t*>(actorValue) + kFormTypeOffset) != 98) return false;
        auto* owner = reinterpret_cast<ActorValueOwnerView*>(reinterpret_cast<std::uint8_t*>(player) + 0x58);
        const float value = owner->GetValue(actorValue);
        if (value < 0.0f || value > 100.0f) return false;
        *condition = value;
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}

// The player's MagicTarget exposes its active-effect list through virtual slot 7.
// Each timed alchemy effect reports its source item and live duration counters.
bool SafeReadPlayerAidEffects(void* player, ActiveAidEffectRow* rows, std::uint32_t capacity, std::uint32_t* rowCount, std::uint32_t* totalEffects, std::uint32_t* alchemySources) noexcept {
    if (!player || !rows || !rowCount || !totalEffects || !alchemySources || capacity == 0) return false;
    *rowCount = 0;
    *totalEffects = 0;
    *alchemySources = 0;
    __try {
        auto* magicTarget = reinterpret_cast<std::uint8_t*>(player) + 0x110;
        auto*** vtable = reinterpret_cast<void***>(magicTarget);
        if (!vtable || !*vtable || !(*vtable)[7]) return false;
        using GetActiveEffectList = void* (__fastcall*)(void*);
        auto getList = reinterpret_cast<GetActiveEffectList>((*vtable)[7]);
        void* list = getList(magicTarget);
        if (!list) return true;
        auto* effects = reinterpret_cast<ArrayView*>(list);
        *totalEffects = effects->count;
        if (effects->count > 256 || (!effects->data && effects->count > 0)) return false;
        if (effects->count == 0) return true;
        auto** effectPointers = static_cast<void**>(effects->data);
        for (std::uint32_t i = 0; i < effects->count && *rowCount < capacity; ++i) {
            void* effect = effectPointers[i];
            if (!effect) continue;
            auto* bytes = static_cast<std::uint8_t*>(effect);
            const float elapsed = *reinterpret_cast<float*>(bytes + 0x70);
            const float duration = *reinterpret_cast<float*>(bytes + 0x74);
            void* source = *reinterpret_cast<void**>(bytes + 0x58);
            if (!source) continue;
            if (*reinterpret_cast<std::uint8_t*>(static_cast<std::uint8_t*>(source) + kFormTypeOffset) != 48) continue; // ALCH
            ++*alchemySources;
            if (duration <= 0.0f || duration > 86400.0f || elapsed < 0.0f || elapsed >= duration) continue;
            const char* name = FormName(source);
            if (!name || !*name) continue;
            auto& row = rows[*rowCount];
            std::uint32_t n = 0;
            while (n + 1 < sizeof(row.name) && name[n]) { row.name[n] = name[n]; ++n; }
            row.name[n] = '\0';
            row.remaining = duration - elapsed;
            row.duration = duration;
            ++*rowCount;
        }
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        *rowCount = 0;
        *totalEffects = 0;
        *alchemySources = 0;
        return false;
    }
}

std::string ItemType(void* form) {
    if (!form) return "other";
    const auto formType = *reinterpret_cast<std::uint8_t*>(reinterpret_cast<std::uint8_t*>(form) + kFormTypeOffset);
    switch (formType) {
    case 29: return "apparel"; // ARMO
    case 33: return "aid";     // INGR
    case 35: return "junk";    // MISC
    case 43: return "weapon";  // WEAP
    case 44: return "ammo";    // AMMO
    case 47: return "other";   // KEYM
    case 48: return "aid";     // ALCH
    case 144: return "mod";    // OMOD
    default: return "other";
    }
}

struct ItemStats {
    float weight = -1.0f;
    std::int32_t value = -1;
};

ItemStats ReadItemStats(void* form) {
    ItemStats stats;
    if (!form) return stats;
    const auto formType = *reinterpret_cast<std::uint8_t*>(reinterpret_cast<std::uint8_t*>(form) + kFormTypeOffset);
    auto* bytes = static_cast<std::uint8_t*>(form);
    switch (formType) {
    case 29: // ARMO: TESObjectARMO::InstanceData
        stats.weight = *reinterpret_cast<float*>(bytes + 0x290);
        stats.value = static_cast<std::int32_t>(*reinterpret_cast<std::uint32_t*>(bytes + 0x298));
        break;
    case 33: // INGR
        stats.weight = *reinterpret_cast<float*>(bytes + 0x128);
        stats.value = static_cast<std::int32_t>(*reinterpret_cast<std::uint32_t*>(bytes + 0x170));
        break;
    case 35: // MISC
        stats.value = static_cast<std::int32_t>(*reinterpret_cast<std::uint32_t*>(bytes + 0xD0));
        stats.weight = *reinterpret_cast<float*>(bytes + 0xE0);
        break;
    case 43: // WEAP: TESObjectWEAP::InstanceData
        stats.weight = *reinterpret_cast<float*>(bytes + 0x284);
        stats.value = static_cast<std::int32_t>(*reinterpret_cast<std::uint32_t*>(bytes + 0x2A4));
        break;
    case 44: // AMMO
        stats.value = static_cast<std::int32_t>(*reinterpret_cast<std::uint32_t*>(bytes + 0xE8));
        stats.weight = *reinterpret_cast<float*>(bytes + 0x158);
        break;
    case 48: // ALCH
        stats.weight = *reinterpret_cast<float*>(bytes + 0x140);
        break;
    default:
        break;
    }
    if (stats.weight < 0.0f || stats.weight > 100000.0f) stats.weight = -1.0f;
    if (stats.value < 0 || stats.value > 100000000) stats.value = -1;
    return stats;
}

std::uintptr_t GameBase() {
    return reinterpret_cast<std::uintptr_t>(GetModuleHandleW(nullptr));
}

const char* FormName(void* form) {
    if (!form) return nullptr;
    auto*** objectVtable = reinterpret_cast<void***>(form);
    if (!objectVtable || !*objectVtable) return nullptr;
    using GetName = const char* (__fastcall*)(void*);
    auto getName = reinterpret_cast<GetName>((*objectVtable)[0x35]);
    return getName ? getName(form) : nullptr;
}

void ReadPlayerQuests(std::uintptr_t base, void* player, std::vector<QuestRow>& active, std::vector<QuestRow>& completed, ReadDiagnostics* diagnostics) {
    if (!base) return;
    const auto objectiveTexts = ReadPlayerObjectives(player, diagnostics);
    auto** handlerAddress = reinterpret_cast<void**>(base + kDataHandlerGlobal);
    void* handler = handlerAddress ? *handlerAddress : nullptr;
    if (!handler) return;
    auto* quests = reinterpret_cast<ArrayView*>(reinterpret_cast<std::uint8_t*>(handler) + kDataHandlerQuestsOffset);
    if (!quests->data || quests->count == 0 || quests->count > 50000) return;
    auto** forms = static_cast<void**>(quests->data);
    constexpr std::uint16_t kQuestCompleted = 0x0002;
    constexpr std::uint16_t kQuestActive = 0x0800;
    for (std::uint32_t i = 0; i < quests->count; ++i) {
        void* form = forms[i];
        if (!form || *reinterpret_cast<std::uint8_t*>(static_cast<std::uint8_t*>(form) + kFormTypeOffset) != 80) continue;
        const auto flags = *reinterpret_cast<std::uint16_t*>(static_cast<std::uint8_t*>(form) + 0xF4);
        const bool isCompleted = (flags & kQuestCompleted) != 0;
        const bool isActive = (flags & kQuestActive) != 0 && !isCompleted;
        if (!isCompleted && !isActive) continue;
        const char* rawName = FormName(form);
        if (!rawName || !*rawName) continue;
        QuestRow row;
        row.name = rawName;
        const auto found = objectiveTexts.find(form);
        if (found != objectiveTexts.end()) row.objectives = found->second;
        if (isActive && active.size() < 512) active.push_back(std::move(row));
        else if (isCompleted && completed.size() < 3000) completed.push_back(std::move(row));
    }
}

const char* MenuName(void* menu) {
    if (!menu) return nullptr;
    auto* ref = reinterpret_cast<FixedStringRef*>(reinterpret_cast<std::uint8_t*>(menu) + kMenuNameOffset);
    auto* entry = ref->data;
    if (!entry) return nullptr;
    if (entry->state & 0x4000) entry = entry->externalData;
    return entry ? entry->text : nullptr;
}

void ReadItemDetails(std::uintptr_t base, void* form, void* extraDataList, ItemRow& row);

std::vector<ItemRow> InventoryRows(std::uintptr_t base, void* reference) {
    std::unordered_map<std::string, ItemRow> totals;
    if (!reference) return {};

    auto* list = *reinterpret_cast<void**>(reinterpret_cast<std::uint8_t*>(reference) + kReferenceInventoryOffset);
    if (!list) return {};
    auto* items = reinterpret_cast<ArrayView*>(reinterpret_cast<std::uint8_t*>(list) + kInventoryItemsOffset);
    if (!items->data || items->count > 20000) return {};
    auto* entries = static_cast<InventoryItem*>(items->data);

    for (std::uint32_t i = 0; i < items->count; ++i) {
        auto* form = entries[i].form;
        const char* rawName = FormName(form);
        if (!rawName || !*rawName) continue;
        std::int32_t count = 0;
        for (auto* stack = entries[i].stacks; stack; stack = stack->next) {
            if (stack->count > 0) count += stack->count;
        }
        if (count > 0) {
            const auto stats = ReadItemStats(form);
            auto [it, inserted] = totals.try_emplace(rawName, ItemRow{rawName, 0, ItemType(form), stats.weight, stats.value});
            if (inserted) ReadItemDetails(base, form, entries[i].stacks ? entries[i].stacks->extraData : nullptr, it->second);
            it->second.count += count;
        }
    }

    std::vector<ItemRow> result;
    result.reserve(totals.size());
    for (auto& [name, row] : totals) result.push_back(std::move(row));
    return result;
}

void ReadDamageTypes(std::uintptr_t base, void* damageTypesArray, std::vector<std::string>& result) {
    if (!damageTypesArray) return;
    auto* values = reinterpret_cast<ArrayView*>(damageTypesArray);
    if (!values->data || values->count == 0 || values->count > 32) return;
    auto* entries = static_cast<DamageTypeValue*>(values->data);
    for (std::uint32_t i = 0; i < values->count; ++i) {
        if (!entries[i].damageType || entries[i].value == 0) continue;
        const char* name = FormName(entries[i].damageType);
        if (!name || !*name) continue;
        result.emplace_back(std::string(name) + " " + std::to_string(entries[i].value));
    }
}

void ReadStackMods(std::uintptr_t base, void* extraDataList, std::vector<std::string>& result) {
    if (!extraDataList) return;
    auto* extra = *reinterpret_cast<void**>(static_cast<std::uint8_t*>(extraDataList) + 0x08); // ExtraDataList::m_data
    for (std::uint32_t i = 0; extra && i < 128; ++i) {
        auto* bytes = static_cast<std::uint8_t*>(extra);
        const std::uint8_t type = bytes[0x12];
        if (type == 0x35) { // ExtraData_ObjectInstance
            auto* data = *reinterpret_cast<void**>(bytes + 0x18);
            if (data) {
                auto* forms = static_cast<std::uint8_t*>(*reinterpret_cast<void**>(data));
                const std::uint32_t blockSize = *reinterpret_cast<std::uint32_t*>(static_cast<std::uint8_t*>(data) + 0x08);
                const std::uint32_t count = blockSize / 8;
                if (forms && count <= 64) {
                    using LookupForm = void* (__fastcall*)(std::uint32_t);
                    auto lookupForm = reinterpret_cast<LookupForm>(base + kLookupFormById);
                    for (std::uint32_t modIndex = 0; modIndex < count; ++modIndex) {
                        const std::uint32_t formId = *reinterpret_cast<std::uint32_t*>(forms + modIndex * 8);
                        void* mod = lookupForm(formId);
                        const char* modName = FormName(mod);
                        if (modName && *modName) result.emplace_back(modName);
                    }
                }
            }
            return;
        }
        extra = *reinterpret_cast<void**>(bytes + 0x08); // BSExtraData::next
    }
}

void ReadItemDetails(std::uintptr_t base, void* form, void* extraDataList, ItemRow& row) {
    if (!base || !form) return;
    const auto formType = *reinterpret_cast<std::uint8_t*>(static_cast<std::uint8_t*>(form) + kFormTypeOffset);
    auto* formBytes = static_cast<std::uint8_t*>(form);
    if (formType == 29) { // ARMO
        row.armorRating = *reinterpret_cast<std::uint16_t*>(formBytes + 0x2A4);
        ReadDamageTypes(base, *reinterpret_cast<void**>(formBytes + 0x280), row.resistances);
        ReadStackMods(base, extraDataList, row.mods);
    } else if (formType == 43) { // WEAP
        row.weaponDamage = *reinterpret_cast<std::uint16_t*>(formBytes + 0x2CA);
        ReadDamageTypes(base, *reinterpret_cast<void**>(formBytes + 0x248), row.resistances);
        if (const char* ammoName = FormName(*reinterpret_cast<void**>(formBytes + 0x200)); ammoName && *ammoName) row.ammo = ammoName;
        row.ammoCapacity = *reinterpret_cast<std::uint16_t*>(formBytes + 0x2C8);
        const float speed = *reinterpret_cast<float*>(formBytes + 0x260);
        const float attackDelay = *reinterpret_cast<float*>(formBytes + 0x270);
        const float maxRange = *reinterpret_cast<float*>(formBytes + 0x26C);
        row.weaponAccuracy = static_cast<std::int32_t>(*reinterpret_cast<std::uint8_t*>(formBytes + 0x2CE));
        if (speed > 0.0f && speed < 1000.0f && attackDelay > 0.0f && attackDelay < 1000.0f)
            row.fireRate = 10.0f * speed / attackDelay;
        if (maxRange > 0.0f && maxRange < 100000.0f) row.weaponRange = maxRange;
        ReadStackMods(base, extraDataList, row.mods);
    }
}

std::vector<EquipmentRow> EquippedRows(std::uintptr_t base, void* player) {
    std::vector<EquipmentRow> equipped;
    if (!player) return {};
    auto* list = *reinterpret_cast<void**>(reinterpret_cast<std::uint8_t*>(player) + kReferenceInventoryOffset);
    if (!list) return {};
    auto* items = reinterpret_cast<ArrayView*>(reinterpret_cast<std::uint8_t*>(list) + kInventoryItemsOffset);
    if (!items->data || items->count > 20000) return {};
    auto* entries = static_cast<InventoryItem*>(items->data);
    for (std::uint32_t i = 0; i < items->count; ++i) {
        auto* form = entries[i].form;
        const auto formType = form ? *reinterpret_cast<std::uint8_t*>(reinterpret_cast<std::uint8_t*>(form) + kFormTypeOffset) : 0;
        if (formType != 29 && formType != 43) continue; // ARMO, WEAP
        const char* rawName = FormName(form);
        if (!rawName || !*rawName) continue;
        for (auto* stack = entries[i].stacks; stack; stack = stack->next) {
            if ((stack->flags & 0x0007) == 0) continue; // equipped in one of three biped/equipment slots
            EquipmentRow row;
            row.name = rawName;
            row.type = formType == 29 ? "apparel" : "weapon";
            auto* formBytes = static_cast<std::uint8_t*>(form);
            if (formType == 29) {
                const std::uint32_t bodyMask = *reinterpret_cast<std::uint32_t*>(formBytes + 0x1E8); // ARMO bipedObject.data.parts
                const std::uint32_t headMask = (1u << 0) | (1u << 1);
                const std::uint32_t torsoMask = (1u << 2);
                const std::uint32_t armsMask = (1u << 3) | (1u << 4);
                const std::uint32_t legsMask = (1u << 7) | (1u << 8);
                const bool head = (bodyMask & headMask) != 0, torso = (bodyMask & torsoMask) != 0;
                const bool arms = (bodyMask & armsMask) != 0, legs = (bodyMask & legsMask) != 0;
                const auto coveredGroups = static_cast<unsigned>(head) + static_cast<unsigned>(torso) + static_cast<unsigned>(arms) + static_cast<unsigned>(legs);
                std::string lowerName = row.name;
                for (auto& ch : lowerName) ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
                const bool vaultSuit = lowerName.find("vault") != std::string::npos &&
                    (lowerName.find("suit") != std::string::npos || lowerName.find("jumpsuit") != std::string::npos || lowerName.find("111") != std::string::npos);
                const bool vaultSuitLocalized = lowerName.find("refugio") != std::string::npos &&
                    (lowerName.find("mono") != std::string::npos || lowerName.find("traje") != std::string::npos);
                const bool pipBoy = lowerName.find("pip-boy") != std::string::npos || lowerName.find("pipboy") != std::string::npos;
                if (!pipBoy && !vaultSuit && !vaultSuitLocalized && coveredGroups < 3) {
                    if (head) row.bodyParts.emplace_back("head");
                    if (torso) row.bodyParts.emplace_back("torso");
                    if (arms) row.bodyParts.emplace_back("arms");
                    if (legs) row.bodyParts.emplace_back("legs");
                }
                // F4SE 0.7.9 TESObjectARMO: instanceData at 0x250, armorRating at +0x54.
                row.armorRating = *reinterpret_cast<std::uint16_t*>(formBytes + 0x2A4);
                const auto stats = ReadItemStats(form);
                row.weight = stats.weight;
                row.value = stats.value;
                void* damageTypes = *reinterpret_cast<void**>(formBytes + 0x280); // instanceData.damageTypes
                ReadDamageTypes(base, damageTypes, row.resistances);
            } else {
                // F4SE 0.7.9 TESObjectWEAP: instance data begins at 0x198.
                row.weaponDamage = *reinterpret_cast<std::uint16_t*>(formBytes + 0x2CA);
                void* damageTypes = *reinterpret_cast<void**>(formBytes + 0x248);
                ReadDamageTypes(base, damageTypes, row.resistances);
                const auto stats = ReadItemStats(form);
                row.weight = stats.weight;
                row.value = stats.value;
                void* ammo = *reinterpret_cast<void**>(formBytes + 0x200);
                if (const char* ammoName = FormName(ammo); ammoName && *ammoName) row.ammo = ammoName;
                row.ammoCapacity = *reinterpret_cast<std::uint16_t*>(formBytes + 0x2C8);
                const float speed = *reinterpret_cast<float*>(formBytes + 0x260);
                const float attackDelay = *reinterpret_cast<float*>(formBytes + 0x270);
                const float maxRange = *reinterpret_cast<float*>(formBytes + 0x26C);
                const auto accuracy = *reinterpret_cast<std::uint8_t*>(formBytes + 0x2CE);
                if (speed > 0.0f && speed < 1000.0f && attackDelay > 0.0f && attackDelay < 1000.0f)
                    row.fireRate = 10.0f * speed / attackDelay;
                if (maxRange > 0.0f && maxRange < 100000.0f) row.weaponRange = maxRange;
                row.weaponAccuracy = static_cast<std::int32_t>(accuracy);
            }
            ReadStackMods(base, stack->extraData, row.mods);
            equipped.push_back(std::move(row));
        }
    }
    return equipped;
}

void AppendJsonString(std::string& out, const std::string& value) {
    out.push_back('"');
    for (const unsigned char ch : value) {
        switch (ch) {
        case '"': out += "\\\""; break;
        case '\\': out += "\\\\"; break;
        case '\b': out += "\\b"; break;
        case '\f': out += "\\f"; break;
        case '\n': out += "\\n"; break;
        case '\r': out += "\\r"; break;
        case '\t': out += "\\t"; break;
        default:
            if (ch < 0x20) {
                constexpr char hex[] = "0123456789abcdef";
                out += "\\u00";
                out.push_back(hex[ch >> 4]);
                out.push_back(hex[ch & 0x0F]);
            } else out.push_back(static_cast<char>(ch));
        }
    }
    out.push_back('"');
}

void AppendRows(std::string& out, const std::vector<ItemRow>& rows) {
    out.push_back('[');
    for (std::size_t i = 0; i < rows.size(); ++i) {
        if (i) out.push_back(',');
        out += "{\"name\":";
        AppendJsonString(out, rows[i].name);
        out += ",\"count\":" + std::to_string(rows[i].count) + ",\"type\":";
        AppendJsonString(out, rows[i].type);
        out += ",\"weight\":" + (rows[i].weight >= 0.0f ? std::to_string(rows[i].weight) : "null");
        out += ",\"value\":" + (rows[i].value >= 0 ? std::to_string(rows[i].value) : "null");
        out += ",\"armorRating\":" + (rows[i].armorRating >= 0 ? std::to_string(rows[i].armorRating) : "null");
        out += ",\"weaponDamage\":" + (rows[i].weaponDamage >= 0 ? std::to_string(rows[i].weaponDamage) : "null");
        out += ",\"ammo\":";
        AppendJsonString(out, rows[i].ammo);
        out += ",\"ammoCapacity\":" + (rows[i].ammoCapacity >= 0 ? std::to_string(rows[i].ammoCapacity) : "null");
        out += ",\"fireRate\":" + (rows[i].fireRate >= 0.0f ? std::to_string(rows[i].fireRate) : "null");
        out += ",\"weaponRange\":" + (rows[i].weaponRange >= 0.0f ? std::to_string(rows[i].weaponRange) : "null");
        out += ",\"weaponAccuracy\":" + (rows[i].weaponAccuracy >= 0 ? std::to_string(rows[i].weaponAccuracy) : "null");
        out += ",\"resistances\":[";
        for (std::size_t j = 0; j < rows[i].resistances.size(); ++j) {
            if (j) out.push_back(',');
            AppendJsonString(out, rows[i].resistances[j]);
        }
        out += "],\"mods\":[";
        for (std::size_t j = 0; j < rows[i].mods.size(); ++j) {
            if (j) out.push_back(',');
            AppendJsonString(out, rows[i].mods[j]);
        }
        out += "]";
        out.push_back('}');
    }
    out.push_back(']');
}

void AppendEquipmentRows(std::string& out, const std::vector<EquipmentRow>& rows) {
    out.push_back('[');
    for (std::size_t i = 0; i < rows.size(); ++i) {
        if (i) out.push_back(',');
        const auto& row = rows[i];
        out += "{\"name\":";
        AppendJsonString(out, row.name);
        out += ",\"type\":";
        AppendJsonString(out, row.type);
        out += ",\"bodyParts\":[";
        for (std::size_t j = 0; j < row.bodyParts.size(); ++j) {
            if (j) out.push_back(',');
            AppendJsonString(out, row.bodyParts[j]);
        }
        out.push_back(']');
        out += ",\"armorRating\":" + (row.armorRating >= 0 ? std::to_string(row.armorRating) : "null");
        out += ",\"weaponDamage\":" + (row.weaponDamage >= 0 ? std::to_string(row.weaponDamage) : "null");
        out += ",\"weight\":" + (row.weight >= 0.0f ? std::to_string(row.weight) : "null");
        out += ",\"value\":" + (row.value >= 0 ? std::to_string(row.value) : "null");
        out += ",\"ammo\":";
        AppendJsonString(out, row.ammo);
        out += ",\"ammoCapacity\":" + (row.ammoCapacity >= 0 ? std::to_string(row.ammoCapacity) : "null");
        out += ",\"fireRate\":" + (row.fireRate >= 0.0f ? std::to_string(row.fireRate) : "null");
        out += ",\"weaponRange\":" + (row.weaponRange >= 0.0f ? std::to_string(row.weaponRange) : "null");
        out += ",\"weaponAccuracy\":" + (row.weaponAccuracy >= 0 ? std::to_string(row.weaponAccuracy) : "null");
        out += ",\"resistances\":[";
        for (std::size_t j = 0; j < row.resistances.size(); ++j) {
            if (j) out.push_back(',');
            AppendJsonString(out, row.resistances[j]);
        }
        out += "],\"mods\":[";
        for (std::size_t j = 0; j < row.mods.size(); ++j) {
            if (j) out.push_back(',');
            AppendJsonString(out, row.mods[j]);
        }
        out += "]}";
    }
    out.push_back(']');
}

void AppendAttributeRows(std::string& out, const std::vector<AttributeRow>& rows) {
    out.push_back('[');
    for (std::size_t i = 0; i < rows.size(); ++i) {
        if (i) out.push_back(',');
        out += "{\"name\":";
        AppendJsonString(out, rows[i].name);
        out += ",\"value\":" + (rows[i].value >= 0.0f ? std::to_string(rows[i].value) : "null") + "}";
    }
    out.push_back(']');
}

void AppendQuestRows(std::string& out, const std::vector<QuestRow>& rows) {
    out.push_back('[');
    for (std::size_t i = 0; i < rows.size(); ++i) {
        if (i) out.push_back(',');
        out += "{\"name\":";
        AppendJsonString(out, rows[i].name);
        out += ",\"objectives\":[";
        for (std::size_t j = 0; j < rows[i].objectives.size(); ++j) {
            if (j) out.push_back(',');
            out += "{\"text\":";
            AppendJsonString(out, rows[i].objectives[j]);
            out += ",\"completed\":false}";
        }
        out.push_back(']');
        out.push_back('}');
    }
    out.push_back(']');
}

void AppendPerkRows(std::string& out, const std::vector<PerkRow>& rows) {
    out.push_back('[');
    for (std::size_t i = 0; i < rows.size(); ++i) {
        if (i) out.push_back(',');
        out += "{\"name\":";
        AppendJsonString(out, rows[i].name);
        out += ",\"special\":";
        AppendJsonString(out, rows[i].special);
        out += ",\"rank\":" + std::to_string(rows[i].rank);
        out += ",\"description\":";
        AppendJsonString(out, rows[i].description);
        out.push_back('}');
    }
    out.push_back(']');
}

void SendSnapshot(const std::string& json) {
    HINTERNET session = WinHttpOpen(L"FalloutInventoryCompanion/0.1", WINHTTP_ACCESS_TYPE_NO_PROXY,
        WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
    if (!session) return;
    WinHttpSetTimeouts(session, 100, 100, 150, 150);
    HINTERNET connection = WinHttpConnect(session, L"127.0.0.1", 47831, 0);
    if (connection) {
        HINTERNET request = WinHttpOpenRequest(connection, L"POST", L"/api/snapshot", nullptr,
            WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES, 0);
        if (request) {
            const wchar_t* headers = L"Content-Type: application/json\r\n";
            WinHttpSendRequest(request, headers, static_cast<DWORD>(-1),
                const_cast<char*>(json.data()), static_cast<DWORD>(json.size()),
                static_cast<DWORD>(json.size()), 0);
            WinHttpCloseHandle(request);
        }
        WinHttpCloseHandle(connection);
    }
    WinHttpCloseHandle(session);
}

void ReleaseRefPointer(void* reference) {
    if (!reference) return;
    auto* refCount = reinterpret_cast<volatile LONG*>(reinterpret_cast<std::uint8_t*>(reference) + 0x28);
    if (InterlockedDecrement(refCount) == 0) {
        auto** vtable = *reinterpret_cast<void***>(reference);
        using DeleteThis = void(__fastcall*)(void*);
        reinterpret_cast<DeleteThis>(vtable[2])(reference);
    }
}

void* CurrentContainer(std::uintptr_t base, RefPointer& heldReference) {
    auto* ui = *reinterpret_cast<void**>(base + kUiGlobal);
    if (!ui) return nullptr;
    auto* stack = reinterpret_cast<ArrayView*>(reinterpret_cast<std::uint8_t*>(ui) + kUiMenuStackOffset);
    if (!stack->data || stack->count == 0 || stack->count > 256) return nullptr;
    auto** menus = static_cast<void**>(stack->data);
    for (std::uint32_t i = stack->count; i > 0; --i) {
        void* menu = menus[i - 1];
        const char* name = MenuName(menu);
        if (!name || std::strcmp(name, "ContainerMenu") != 0) continue;
        const std::uint32_t handle = *reinterpret_cast<std::uint32_t*>(reinterpret_cast<std::uint8_t*>(menu) + kContainerRefOffset);
        if (!handle) return nullptr;
        using LookupRef = bool(__fastcall*)(const std::uint32_t&, RefPointer&);
        auto lookup = reinterpret_cast<LookupRef>(base + kLookupRefByHandle);
        return lookup(handle, heldReference) ? heldReference.object : nullptr;
    }
    return nullptr;
}

std::string MakeSnapshot(std::uintptr_t base) {
    auto** playerGlobal = reinterpret_cast<void**>(base + kPlayerGlobal);
    void* player = playerGlobal ? *playerGlobal : nullptr;
    const auto playerRows = InventoryRows(base, player);
    const auto equipmentRows = EquippedRows(base, player);
    RefPointer containerHold{};
    void* container = CurrentContainer(base, containerHold);
    const auto containerRows = container ? InventoryRows(base, container) : std::vector<ItemRow>{};
    const char* containerRawName = container ? FormName(container) : nullptr;
    ReadDiagnostics readDiagnostics{};
    const auto playerPerks = ReadPlayerPerks(base, player, &readDiagnostics);

    float playerHealth = -1.0f, playerMaxHealth = -1.0f;
    const bool hasHealth = SafeReadPlayerHealth(base, player, &playerHealth, &playerMaxHealth);
    float playerRadiation = -1.0f;
    const bool hasRadiation = SafeReadPlayerRadiation(base, player, &playerRadiation);
    float actionPoints = -1.0f, maxActionPoints = -1.0f;
    const bool hasActionPoints = SafeReadPlayerActorValue(base, player, 0x000002D5, &actionPoints, &maxActionPoints);
    float currentCarryWeight = -1.0f, carryCapacity = -1.0f;
    const bool hasCarryWeight = SafeReadPlayerCarryWeight(base, player, &currentCarryWeight, &carryCapacity);
    const struct { const char* name; std::uint32_t formId; } specialDefinitions[] = {
        {"Fuerza", 0x000002C2}, {"Percepción", 0x000002C3}, {"Resistencia", 0x000002C4},
        {"Carisma", 0x000002C5}, {"Inteligencia", 0x000002C6}, {"Agilidad", 0x000002C7}, {"Suerte", 0x000002C8}
    };
    std::vector<AttributeRow> specialRows;
    for (const auto& definition : specialDefinitions) {
        float value = -1.0f;
        if (SafeReadPlayerActorValue(base, player, definition.formId, &value)) specialRows.push_back({definition.name, value});
    }
    const struct { const char* name; std::uint32_t formId; } extraDefinitions[] = {
        {"Experiencia", 0x000002C9}, {"Resistencia al daño", 0x000002E3}, {"Resistencia al veneno", 0x000002E4},
        {"Resistencia al fuego", 0x000002E5}, {"Resistencia eléctrica", 0x000002E6}, {"Resistencia a la energía", 0x000002EB}
    };
    std::vector<AttributeRow> extraRows;
    for (const auto& definition : extraDefinitions) {
        float value = -1.0f;
        if (SafeReadPlayerActorValue(base, player, definition.formId, &value)) extraRows.push_back({definition.name, value});
    }
    std::vector<QuestRow> activeQuests, completedQuests;
    ReadPlayerQuests(base, player, activeQuests, completedQuests, &readDiagnostics);
    struct LimbReading { const char* name; std::uint32_t formId; float value; bool valid; };
    LimbReading limbs[] = {
        {"Cabeza", 0x0000036C, 0.0f, false}, {"Torso", 0x0000036D, 0.0f, false},
        {"Brazo izq.", 0x0000036E, 0.0f, false}, {"Brazo der.", 0x0000036F, 0.0f, false},
        {"Pierna izq.", 0x00000370, 0.0f, false}, {"Pierna der.", 0x00000371, 0.0f, false}
    };
    for (auto& limb : limbs) limb.valid = SafeReadPlayerLimbCondition(base, player, limb.formId, &limb.value);
    ActiveAidEffectRow activeAidEffects[64]{};
    std::uint32_t activeAidEffectCount = 0;
    std::uint32_t playerMagicEffectCount = 0, playerAlchemySourceCount = 0;
    const bool hasActiveAidEffects = SafeReadPlayerAidEffects(player, activeAidEffects, static_cast<std::uint32_t>(std::size(activeAidEffects)), &activeAidEffectCount, &playerMagicEffectCount, &playerAlchemySourceCount);

    std::string json = "{\"playerItems\":";
    AppendRows(json, playerRows);
    json += ",\"playerEquipment\":";
    AppendEquipmentRows(json, equipmentRows);
    json += ",\"playerHealth\":";
    json += hasHealth ? std::to_string(playerHealth) : "null";
    json += ",\"playerMaxHealth\":";
    json += hasHealth ? std::to_string(playerMaxHealth) : "null";
    json += ",\"playerRadiation\":";
    json += hasRadiation ? std::to_string(playerRadiation) : "null";
    json += ",\"playerActionPoints\":";
    json += hasActionPoints ? std::to_string(actionPoints) : "null";
    json += ",\"playerMaxActionPoints\":";
    json += hasActionPoints ? std::to_string(maxActionPoints) : "null";
    json += ",\"playerCarryCapacity\":";
    json += hasCarryWeight ? std::to_string(carryCapacity) : "null";
    json += ",\"playerSpecial\":";
    AppendAttributeRows(json, specialRows);
    json += ",\"playerExtras\":";
    AppendAttributeRows(json, extraRows);
    json += ",\"playerPerks\":";
    AppendPerkRows(json, playerPerks);
    json += ",\"readerDiagnostics\":{\"baseFormId\":" + std::to_string(readDiagnostics.baseFormId);
    json += ",\"baseFormType\":" + std::to_string(readDiagnostics.baseFormType);
    json += ",\"perkArrayOffset\":" + std::to_string(readDiagnostics.perkArrayOffset);
    json += ",\"perkArrayCount\":" + std::to_string(readDiagnostics.perkArrayCount);
    json += ",\"validPerkForms\":" + std::to_string(readDiagnostics.validPerkForms);
    json += ",\"categorizedPerks\":" + std::to_string(readDiagnostics.categorizedPerks);
    json += ",\"objectiveArrayCount\":" + std::to_string(readDiagnostics.objectiveArrayCount);
    json += ",\"objectiveTextCount\":" + std::to_string(readDiagnostics.objectiveTextCount) + "}";
    json += ",\"activeQuests\":";
    AppendQuestRows(json, activeQuests);
    json += ",\"completedQuests\":";
    AppendQuestRows(json, completedQuests);
    json += ",\"playerLimbs\":";
    json.push_back('[');
    for (std::size_t i = 0; i < std::size(limbs); ++i) {
        if (i) json.push_back(',');
        json += "{\"name\":";
        AppendJsonString(json, limbs[i].name);
        json += ",\"value\":";
        json += limbs[i].valid ? std::to_string(limbs[i].value) : "null";
        json.push_back('}');
    }
    json.push_back(']');
    json += ",\"playerMagicEffectCount\":";
    json += hasActiveAidEffects ? std::to_string(playerMagicEffectCount) : "null";
    json += ",\"playerAlchemySourceCount\":";
    json += hasActiveAidEffects ? std::to_string(playerAlchemySourceCount) : "null";
    json += ",\"playerAidEffects\":";
    if (hasActiveAidEffects) {
        json.push_back('[');
        for (std::uint32_t i = 0; i < activeAidEffectCount; ++i) {
            if (i) json.push_back(',');
            json += "{\"name\":";
            AppendJsonString(json, activeAidEffects[i].name);
            json += ",\"remaining\":" + std::to_string(activeAidEffects[i].remaining);
            json += ",\"duration\":" + std::to_string(activeAidEffects[i].duration) + "}";
        }
        json.push_back(']');
    } else json += "null";
    json += ",\"playerWeight\":";
    json += hasCarryWeight ? std::to_string(currentCarryWeight) : "null";
    json += ",\"containerName\":";
    if (containerRawName && *containerRawName) AppendJsonString(json, containerRawName);
    else json += "null";
    json += ",\"containerItems\":";
    if (container) AppendRows(json, containerRows);
    else json += "null";
    json.push_back('}');
    ReleaseRefPointer(containerHold.object);
    return json;
}

class SnapshotTask final : public TaskDelegate {
public:
    void Run() override {
        const ULONGLONG now = GetTickCount64();
        if (now - lastSent_ < 800) return;
        lastSent_ = now;
        SendSnapshot(MakeSnapshot(GameBase()));
    }
private:
    ULONGLONG lastSent_ = 0;
};
} // namespace

struct F4SEPluginVersionData {
    std::uint32_t dataVersion;
    std::uint32_t pluginVersion;
    char name[256];
    char author[256];
    std::uint32_t addressIndependence;
    std::uint32_t structureIndependence;
    std::uint32_t compatibleVersions[16];
    std::uint32_t seVersionRequired;
    std::uint32_t reservedNonBreaking;
    std::uint32_t reservedBreaking;
    std::uint8_t reserved[512];
};

extern "C" __declspec(dllexport) F4SEPluginVersionData F4SEPlugin_Version = {
    1, 1, "FalloutInventoryBridge", "Codex", 0, 0, { kRuntime111240 }, 0, 0, 0, {}
};
extern "C" __declspec(dllexport) bool F4SEPlugin_Query(const F4SEInterface* f4se, PluginInfo* info) {
    if (!f4se || !info || f4se->runtimeVersion != kRuntime111240 || f4se->isEditor) return false;
    info->infoVersion = 1;
    info->name = "FalloutInventoryBridge";
    info->version = 1;
    return true;
}

extern "C" __declspec(dllexport) bool F4SEPlugin_Load(const F4SEInterface* f4se) {
    if (!f4se || f4se->runtimeVersion != kRuntime111240 || !f4se->QueryInterface) return false;
    auto* tasks = static_cast<TaskInterface*>(f4se->QueryInterface(kTaskInterface));
    if (!tasks || tasks->interfaceVersion < 1 || !tasks->AddTaskPermanent) return false;
    tasks->AddTaskPermanent(new SnapshotTask());
    return true;
}

