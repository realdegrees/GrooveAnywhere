#include <vise.hpp>
#include <vise_natives.hpp>

#include <windows.h>

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>

namespace {

constexpr uint64_t kBlockReasonRva = 0x00C04940u;
constexpr uint8_t kBlockReasonStart[] = {0x56, 0x57, 0x48, 0x83, 0xEC, 0x28};
constexpr uint64_t kRemainingBlockReasonsRva = 0x02FD6C50u;
constexpr uint64_t kSetParamRva = 0x00264AC0u;
constexpr uint8_t kSetParamStart[] = {0x41, 0x57, 0x41, 0x56, 0x41, 0x55, 0x41, 0x54};
constexpr uint64_t kPlayerPedRva = 0x0AB56E38u;
constexpr uint64_t kComponentStrideRva = 0x0ABBEECCu;
constexpr uint64_t kComponentIndexRva = 0x0ABBEED8u;
constexpr uint64_t kComponentPoolsRva = 0x0ABBEEE8u;
constexpr uint64_t kActionManagerRva = 0x0A9B3E18u;
constexpr uint32_t kDanceObjectOffset = 0x1DC0u;
constexpr uint32_t kDanceTag = 0x163DF0B6u;
constexpr uint32_t kDanceAction = 0xD92ED99Eu;
constexpr uint32_t kMeleeActions[] = {0x5163563Du, 0xEFEB5DBFu};
constexpr uint32_t kR2 = 0x300Cu;
constexpr int kBlockedByHeadphones = 10;
constexpr float kReach = 3.5f;
constexpr uint64_t kEntityPoolsRva = 0x0ABBE7C0u;
constexpr uint32_t kPedPoolType = 3u;
constexpr uint32_t kEntityPositionOffset = 0x70u;
constexpr uint32_t kMaxPeds = 4096u;
constexpr float kFacing = 0.5f;
constexpr uint64_t kLifeStatesRva = 0x07C331D8u;
constexpr uint32_t kHumanModelType = 0xF6A70676u;
constexpr double kHoldOffSeconds = 2.0;
constexpr double kFightHoldOffSeconds = 5.0;
constexpr double kCheckSeconds = 0.1;

constexpr uint64_t kGrappleRefusalRva = 0x0379E6E0u;
constexpr uint8_t kGrappleRefusalStart[] = {0x41, 0x56, 0x56, 0x57, 0x55, 0x53, 0x48, 0x83, 0xEC, 0x30, 0x49, 0x89, 0xD6, 0x8B, 0x05};
constexpr uint64_t kHasTagRva = 0x00066B50u;

constexpr uint64_t kPartPoolRva = 0x0758FC30u;
constexpr uint32_t kPartSize = 0x20u;
constexpr uint32_t kMaxParts = 65536u;
constexpr uint32_t kRadioPart = 0x6E24E5B7u;
constexpr uint64_t kCarRadioVtableRva = 0x0662D490u;
constexpr uint32_t kCarRadioStationOffset = 0x230u;
constexpr uint32_t kCarRadioVolumeOffset = 0x40Cu;
constexpr uint32_t kCarRadioOpenOffset = 0x440u;
constexpr float kMuffledLoudness = 0.5f;
constexpr uint64_t kMediaVolumeRva = 0x09F15E98u;
constexpr int32_t kMediaVolumeFull = 10;
constexpr int32_t kMediaVolumeMax = 20;
constexpr float kMediaBoostShare = 0.5f;
constexpr float kMusicMinRange = 4.0f;
constexpr uint32_t kCarRadioOnOffset = 0x447u;
constexpr uint32_t kCarRadioOwnerOffset = 0x458u;
constexpr uint8_t kVehiclePoolType = 2u;
constexpr float kMusicRange = 25.0f;
constexpr float kCarHeight = 6.0f;
constexpr float kCarStillSpeed = 1.0f;
constexpr double kCarSeenSeconds = 1.0;
constexpr size_t kCarsTracked = 32;
constexpr size_t kCarsChecked = 4;
constexpr uint64_t kRadioManagerRva = 0x0AB5CDF8u;
constexpr uint32_t kStationsOffset = 0x40u;
constexpr uint32_t kStationCountOffset = 0x840u;
constexpr uint32_t kMaxStations = 256u;
constexpr uint32_t kStationEmitterCountOffset = 0x354u;
constexpr uint32_t kStationEmittersOffset = 0x358u;
constexpr uint32_t kMaxStationEmitters = 256u;
constexpr uint64_t kSpeakerVtableRva = 0x061D96F0u;
constexpr uint32_t kSpeakerVolumeOffset = 0x39Cu;
constexpr uint32_t kSpeakerAlwaysOnOffset = 0x3D4u;
constexpr uint32_t kSpeakerPlayerControlledOffset = 0x3D5u;
constexpr uint32_t kSpeakerOnOffset = 0x3D7u;
constexpr uint32_t kSpeakerPropOffset = 0x3E8u;
constexpr uint32_t kSpeakerPositionOffset = 0x3F0u;
constexpr uint32_t kEntityInteriorOffset = 0xA0u;
constexpr uint64_t kEntityHandleRva = 0x002A6520u;
constexpr uint8_t kEntityHandleStart[] = {0x41, 0x56, 0x56, 0x57, 0x53, 0x48, 0x83, 0xEC, 0x38};

constexpr char kDefaultSettings[] =
    "; Let cars that are driving count as music too, not only cars that are standing still.\n"
    "include_moving_cars = false\n";

using GrappleRefusal = int(void* attacker, void* target, uint8_t, uint8_t, uint8_t);
using HasTag = bool(void* params, uint32_t hash);
using BlockReason = int(void* ped);
using SetParam = uint64_t(void* params, uint64_t hash, void* value, uint16_t count);
using EntityHandle = void(void* entity, vise::NativeHandle* out, int mode);

struct Mod {
    vise::Host host{nullptr};
    vise_handle_t tick{};
    uintptr_t base = 0;
    BlockReason* block_reason = nullptr;
    SetParam* set_param = nullptr;
    double since_check = 0.0;
    double held_off = 0.0;
    bool tag_on = false;
    double clock = 0.0;
    bool moving_cars = false;
};

Mod g_mod;

template <typename T>
bool safe_read(uintptr_t address, T& out)
{
    SIZE_T got = 0;
    return address >= 0x10000u &&
           ReadProcessMemory(GetCurrentProcess(), reinterpret_cast<const void*>(address), &out, sizeof(out),
                             &got) &&
           got == sizeof(out);
}

void* player_ped()
{
    return *reinterpret_cast<void**>(g_mod.base + kPlayerPedRva);
}

int block_reason_detour(void* ped)
{
    const int reason = g_mod.block_reason(ped);
    if (reason != kBlockedByHeadphones || ped != player_ped())
        return reason;
    return reinterpret_cast<BlockReason*>(g_mod.base + kRemainingBlockReasonsRva)(ped);
}

uintptr_t component(uint32_t index, uint32_t slot)
{
    if ((index & 0x3E0000u) != 0x60000u)
        return 0u;
    uint32_t stride = 0;
    uintptr_t table = 0, pools = 0, start = 0, size = 0;
    uint16_t entry = 0xFFFFu;
    if (!safe_read(g_mod.base + kComponentStrideRva, stride) ||
        !safe_read(g_mod.base + kComponentIndexRva, table) || !safe_read(g_mod.base + kComponentPoolsRva, pools) ||
        !safe_read(table + (static_cast<uintptr_t>(index & 0x1FFFFu) * stride + slot) * 2u, entry) ||
        entry == 0xFFFFu || !safe_read(pools + slot * 0x10u, start) || !safe_read(pools + slot * 0x10u + 8u, size))
        return 0u;
    return start + entry * size;
}

enum class R2 { Free, Taken, Fighting, Dancing };

bool melee_busy(uint32_t state)
{
    return state == 0x3u || state == 0xEu || state == 0x194u || state == 0x201u;
}

R2 r2_state()
{
    uintptr_t manager = 0, table = 0;
    uint32_t heads = 0;
    if (!safe_read(g_mod.base + kActionManagerRva, manager) || !safe_read(manager + 0x90u, table) ||
        !safe_read(manager + 0x98u, heads) || heads > 4096u)
        return R2::Free;
    for (uint32_t h = 0; h < heads; ++h) {
        uintptr_t node = 0;
        if (!safe_read(table + h * 8u, node))
            return R2::Free;
        for (int hop = 0; node != 0u && hop < 64; ++hop) {
            uint32_t key = 0, count = 0;
            uintptr_t entries = 0, next = 0;
            if (!safe_read(node, key) || !safe_read(node + 0x14u, count) || !safe_read(node + 0x18u, entries) ||
                !safe_read(node + 0x38u, next))
                return R2::Free;
            if (key == kR2 && count < 200u) {
                R2 result = R2::Free;
                for (uint32_t i = 0; i < count; ++i) {
                    uintptr_t action = 0;
                    uint32_t hash = 0, state = 0;
                    if (!safe_read(entries + i * 8u, action) || !safe_read(action + 0x24u, hash) ||
                        !safe_read(action + 0x70u, state))
                        continue;
                    if (hash == kDanceAction) {
                        if (state != 0x1u && state != 0x1Au && state != 0x11u && state != 0x14u)
                            return R2::Dancing;
                    } else if (hash == kMeleeActions[0] || hash == kMeleeActions[1]) {
                        if (melee_busy(state))
                            result = R2::Fighting;
                    } else if (result == R2::Free && (state == 0x1u || state == 0x1Au || state == 0xB4u)) {
                        result = R2::Taken;
                    }
                }
                return result;
            }
            node = next;
        }
    }
    return R2::Free;
}

bool call(uint64_t hash, vise::NativeCall& c)
{
    return g_mod.host.invoke_native(hash, c) == VISE_OK;
}

vise::NativeHandle my_ped()
{
    vise::NativeCall c;
    return call(vise::natives::PLAYER::PLAYER_PED_ID, c) ? c.return_handle() : vise::NativeHandle{};
}

bool ped_check(uint64_t hash, vise::NativeHandle ped)
{
    vise::NativeCall c;
    c.push_handle(ped);
    return call(hash, c) && c.return_bool();
}

bool vec_of(uint64_t hash, vise::NativeHandle ped, bool extra, vise::Vec3& out)
{
    vise::NativeCall c;
    c.push_handle(ped);
    if (extra)
        c.push_bool(true);
    if (!call(hash, c))
        return false;
    out = c.return_vec3();
    return true;
}

constexpr float kCellSize = 32.0f;

struct Position {
    float x, y, z;
    int16_t cell_x, cell_y;
};

bool person(uintptr_t ped)
{
    uintptr_t body = 0, model = 0, states = 0;
    uint32_t type = 0, index = 0;
    uint8_t life = 0;
    if (!safe_read(ped + 0x28u, body) || body == 0u || !safe_read(ped + 0x20u, model) ||
        !safe_read(model + 0x264u, type) || (type != 0u && type != kHumanModelType))
        return false;
    if (safe_read(ped + 0x9Cu, index) && (index & 0x1FFFFu) != 0x1FFFFu &&
        safe_read(g_mod.base + kLifeStatesRva, states) && safe_read(states + (index & 0x1FFFFu), life) &&
        (life == 5u || life == 6u))
        return false;
    return true;
}

int grapple_refusal(uintptr_t player, uintptr_t target)
{
    __try {
        return reinterpret_cast<GrappleRefusal*>(g_mod.base + kGrappleRefusalRva)(
            reinterpret_cast<void*>(player), reinterpret_cast<void*>(target), 0u, 0u, 0u);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return -1;
    }
}

bool someone_in_reach(uintptr_t player, const vise::Vec3& forward)
{
    Position me{};
    uintptr_t pool = 0, start = 0, marks = 0;
    uint32_t stride = 0, count = 0, mask = 0;
    if (!safe_read(player + kEntityPositionOffset, me) ||
        !safe_read(g_mod.base + kEntityPoolsRva + kPedPoolType * 8u, pool) || !safe_read(pool, start) ||
        !safe_read(pool + 0x08u, stride) || !safe_read(pool + 0x0Cu, count) || !safe_read(pool + 0x28u, marks) ||
        !safe_read(pool + 0x30u, mask) || count == 0u || count > kMaxPeds || stride == 0u)
        return false;
    static uint32_t flags[kMaxPeds];
    SIZE_T got = 0;
    if (!ReadProcessMemory(GetCurrentProcess(), reinterpret_cast<const void*>(marks), flags, count * 4u, &got) ||
        got != count * 4u)
        return false;
    for (uint32_t i = 0; i < count; ++i) {
        if ((flags[i] & mask) != mask)
            continue;
        const uintptr_t other = start + static_cast<uintptr_t>(i) * stride;
        uint8_t type = 0;
        Position where{};
        if (other == player || !safe_read(other + 0x30u, type) || type != kPedPoolType ||
            !safe_read(other + kEntityPositionOffset, where))
            continue;
        const float dx = where.x - me.x + static_cast<float>(where.cell_x - me.cell_x) * kCellSize;
        const float dy = where.y - me.y + static_cast<float>(where.cell_y - me.cell_y) * kCellSize;
        const float dz = where.z - me.z;
        const float distance = std::sqrt(dx * dx + dy * dy);
        if (distance <= kReach && std::fabs(dz) < 1.5f &&
            (distance < 0.01f || (dx * forward.x + dy * forward.y) / distance > kFacing) && person(other) &&
            grapple_refusal(player, other) == 0)
            return true;
    }
    return false;
}

struct CarSeen {
    uintptr_t car;
    Position where;
    double at;
};

CarSeen g_cars[kCarsTracked];

bool car_still(uintptr_t car, const Position& where)
{
    CarSeen* seen = nullptr;
    CarSeen* oldest = &g_cars[0];
    for (CarSeen& entry : g_cars) {
        if (entry.car == car)
            seen = &entry;
        if (entry.at < oldest->at)
            oldest = &entry;
    }
    const double elapsed = seen != nullptr ? g_mod.clock - seen->at : 0.0;
    bool still = false;
    if (elapsed > 0.0 && elapsed <= kCarSeenSeconds) {
        const float dx = where.x - seen->where.x + static_cast<float>(where.cell_x - seen->where.cell_x) * kCellSize;
        const float dy = where.y - seen->where.y + static_cast<float>(where.cell_y - seen->where.cell_y) * kCellSize;
        const float dz = where.z - seen->where.z;
        still = std::sqrt(dx * dx + dy * dy + dz * dz) <= kCarStillSpeed * static_cast<float>(elapsed);
    }
    *(seen != nullptr ? seen : oldest) = {car, where, g_mod.clock};
    return still;
}

float media_loudness()
{
    const int32_t setting = *reinterpret_cast<const int32_t*>(g_mod.base + kMediaVolumeRva);
    if (setting < 0 || setting > kMediaVolumeMax)
        return 1.0f;
    const float media = static_cast<float>(setting) / static_cast<float>(kMediaVolumeFull);
    return media > 1.0f ? 1.0f + (media - 1.0f) * kMediaBoostShare : media;
}

float music_range(float loudness)
{
    return kMusicRange * loudness > kMusicMinRange ? kMusicRange * loudness : kMusicMinRange;
}

size_t cars_in_range(uintptr_t player, uintptr_t (&cars)[kCarsChecked])
{
    size_t found = 0;
    __try {
        const uintptr_t pool = *reinterpret_cast<const uintptr_t*>(g_mod.base + kPartPoolRva);
        if (pool == 0u)
            return false;
        const uintptr_t start = *reinterpret_cast<const uintptr_t*>(pool);
        const uint32_t size = *reinterpret_cast<const uint32_t*>(pool + 0x08u);
        const uint32_t count = *reinterpret_cast<const uint32_t*>(pool + 0x0Cu);
        const uint32_t* marks = *reinterpret_cast<const uint32_t* const*>(pool + 0x28u);
        const uint32_t mask = *reinterpret_cast<const uint32_t*>(pool + 0x30u);
        if (start == 0u || marks == nullptr || size != kPartSize || count > kMaxParts)
            return 0u;
        const float media = media_loudness();
        if (media <= 0.0f)
            return 0u;
        const Position me = *reinterpret_cast<const Position*>(player + kEntityPositionOffset);
        const uintptr_t car_radio = g_mod.base + kCarRadioVtableRva;
        for (uint32_t i = 0; i < count; ++i) {
            const uintptr_t part = start + static_cast<uintptr_t>(i) * kPartSize;
            if (*reinterpret_cast<const uint32_t*>(part + 0x18u) != kRadioPart || (marks[i] & mask) != mask)
                continue;
            const uintptr_t radio = *reinterpret_cast<const uintptr_t*>(part);
            if (radio == 0u || *reinterpret_cast<const uintptr_t*>(radio) != car_radio ||
                *reinterpret_cast<const uint8_t*>(radio + kCarRadioOnOffset) != 1u ||
                *reinterpret_cast<const uintptr_t*>(radio + kCarRadioStationOffset) == 0u)
                continue;
            const float volume = *reinterpret_cast<const float*>(radio + kCarRadioVolumeOffset);
            const uintptr_t car = *reinterpret_cast<const uintptr_t*>(radio + kCarRadioOwnerOffset);
            if (!(volume > 0.0f) || car == 0u || *reinterpret_cast<const uint8_t*>(car + 0x30u) != kVehiclePoolType)
                continue;
            float open = *reinterpret_cast<const float*>(radio + kCarRadioOpenOffset);
            open = open > 0.0f ? (open < 1.0f ? open : 1.0f) : 0.0f;
            const float loudness =
                media * (volume < 1.0f ? volume : 1.0f) * (kMuffledLoudness + (1.0f - kMuffledLoudness) * open);
            const float range = music_range(loudness);
            const Position where = *reinterpret_cast<const Position*>(car + kEntityPositionOffset);
            const float dx = where.x - me.x + static_cast<float>(where.cell_x - me.cell_x) * kCellSize;
            const float dy = where.y - me.y + static_cast<float>(where.cell_y - me.cell_y) * kCellSize;
            if (dx * dx + dy * dy <= range * range && std::fabs(where.z - me.z) < kCarHeight &&
                (g_mod.moving_cars || car_still(car, where))) {
                cars[found++] = car;
                if (found == kCarsChecked)
                    break;
            }
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {
    }
    return found;
}

bool entity_handle(uintptr_t entity, vise::NativeHandle& out)
{
    __try {
        reinterpret_cast<EntityHandle*>(g_mod.base + kEntityHandleRva)(reinterpret_cast<void*>(entity), &out, 2);
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}

bool usable(vise::NativeHandle handle)
{
    const uint32_t lanes[] = {static_cast<uint32_t>(handle.lo), static_cast<uint32_t>(handle.lo >> 32u),
                              static_cast<uint32_t>(handle.hi), static_cast<uint32_t>(handle.hi >> 32u)};
    for (const uint32_t lane : lanes)
        if (lane == 0xFFFFFFFFu)
            return false;
    return handle.valid();
}

// A car's radio data keeps reading "on" after the game has switched the radio off, so the game decides.
bool radio_on(uintptr_t car)
{
    alignas(16) vise::NativeHandle handle{};
    if (!entity_handle(car, handle) || !usable(handle))
        return false;
    vise::NativeCall c;
    c.push_handle(handle);
    c.push_bool(false);
    return call(vise::natives::AUDIO::_GET_ENTITY_RADIO_IS_ON, c) && c.return_bool();
}

bool car_radio_near(uintptr_t player)
{
    uintptr_t cars[kCarsChecked];
    const size_t found = cars_in_range(player, cars);
    for (size_t i = 0; i < found; ++i)
        if (radio_on(cars[i]))
            return true;
    return false;
}

vise::Vec3 world_position(uintptr_t entity)
{
    const Position at = *reinterpret_cast<const Position*>(entity + kEntityPositionOffset);
    return {at.x + static_cast<float>(at.cell_x) * kCellSize, at.y + static_cast<float>(at.cell_y) * kCellSize, at.z};
}

bool speaker_near(uintptr_t player)
{
    __try {
        const uintptr_t manager = *reinterpret_cast<const uintptr_t*>(g_mod.base + kRadioManagerRva);
        const float media = media_loudness();
        if (manager == 0u || media <= 0.0f)
            return false;
        const uint32_t stations = *reinterpret_cast<const uint32_t*>(manager + kStationCountOffset);
        if (stations > kMaxStations)
            return false;
        const uintptr_t speaker_vtable = g_mod.base + kSpeakerVtableRva;
        const vise::Vec3 me = world_position(player);
        const uint16_t my_interior = *reinterpret_cast<const uint16_t*>(player + kEntityInteriorOffset);
        for (uint32_t s = 0; s < stations; ++s) {
            const uintptr_t station = *reinterpret_cast<const uintptr_t*>(manager + kStationsOffset + s * 8u);
            if (station == 0u)
                continue;
            const uint32_t count = *reinterpret_cast<const uint32_t*>(station + kStationEmitterCountOffset);
            const uintptr_t emitters = *reinterpret_cast<const uintptr_t*>(station + kStationEmittersOffset);
            if (emitters == 0u || count > kMaxStationEmitters)
                continue;
            for (uint32_t i = 0; i < count; ++i) {
                const uintptr_t speaker = *reinterpret_cast<const uintptr_t*>(emitters + i * 8u);
                if (speaker == 0u || *reinterpret_cast<const uintptr_t*>(speaker) != speaker_vtable ||
                    *reinterpret_cast<const uint8_t*>(speaker + kSpeakerOnOffset) != 1u ||
                    *reinterpret_cast<const uint8_t*>(speaker + kSpeakerAlwaysOnOffset) != 1u ||
                    *reinterpret_cast<const uint8_t*>(speaker + kSpeakerPlayerControlledOffset) != 0u)
                    continue;
                const float volume = *reinterpret_cast<const float*>(speaker + kSpeakerVolumeOffset);
                if (!(volume > 0.0f))
                    continue;
                float loudness = media * (volume < 1.0f ? volume : 1.0f);
                vise::Vec3 where{};
                const uintptr_t prop = *reinterpret_cast<const uintptr_t*>(speaker + kSpeakerPropOffset);
                if (prop != 0u) {
                    where = world_position(prop);
                    if (*reinterpret_cast<const uint16_t*>(prop + kEntityInteriorOffset) != my_interior)
                        loudness *= kMuffledLoudness;
                } else {
                    const float* fixed = reinterpret_cast<const float*>(speaker + kSpeakerPositionOffset);
                    if (fixed[0] == 0.0f && fixed[1] == 0.0f && fixed[2] == 0.0f)
                        continue;
                    where = {fixed[0], fixed[1], fixed[2]};
                }
                const float range = music_range(loudness);
                const float dx = where.x - me.x, dy = where.y - me.y, dz = where.z - me.z;
                if (dx * dx + dy * dy + dz * dz <= range * range)
                    return true;
            }
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {
    }
    return false;
}

bool own_radio_playing()
{
    vise::NativeCall on, started;
    return call(vise::natives::AUDIO::_GET_LOCAL_PLAYER_RADIO_IS_ON, on) && on.return_bool() &&
           call(vise::natives::AUDIO::_GET_PLAYER_RADIO_STATION_HAS_STARTED, started) && started.return_bool();
}

bool dancing(uintptr_t owner)
{
    uintptr_t dance = 0;
    uint32_t state = 0;
    return owner != 0u && safe_read(owner + kDanceObjectOffset, dance) && safe_read(dance + 0x58u, state) &&
           state == 1u;
}

bool in_vehicle(vise::NativeHandle ped)
{
    vise::NativeCall c;
    c.push_handle(ped);
    c.push_bool(true);
    c.push_bool(false);
    c.push_bool(false);
    return call(vise::natives::PED::IS_PED_IN_ANY_VEHICLE, c) && c.return_bool();
}

enum class Gate { Open, Closed, Contested };

Gate groove_gate(uintptr_t ped_pointer)
{
    const vise::NativeHandle ped = my_ped();
    if (!ped.valid() || in_vehicle(ped) ||
        (!own_radio_playing() && !speaker_near(ped_pointer) && !car_radio_near(ped_pointer)))
        return Gate::Closed;
    vise::Vec3 forward{};
    if (!vec_of(vise::natives::ENTITY::GET_ENTITY_FORWARD_VECTOR, ped, false, forward))
        return Gate::Closed;
    return someone_in_reach(ped_pointer, forward) ? Gate::Contested : Gate::Open;
}

bool tag_set(uintptr_t params)
{
    __try {
        return reinterpret_cast<HasTag*>(g_mod.base + kHasTagRva)(reinterpret_cast<void*>(params), kDanceTag);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}

bool write_tag(uintptr_t params, bool on)
{
    uint32_t value = on ? 1u : 0u;
    __try {
        g_mod.set_param(reinterpret_cast<void*>(params), kDanceTag, &value, 0x8000u);
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}

void load_settings()
{
    HMODULE self = nullptr;
    wchar_t path[MAX_PATH];
    if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                            reinterpret_cast<LPCWSTR>(&g_mod), &self))
        return;
    const DWORD length = GetModuleFileNameW(self, path, MAX_PATH);
    if (length < 4u || length >= MAX_PATH)
        return;
    wcscpy_s(path + length - 3u, 4u, L"ini");
    FILE* file = nullptr;
    if (_wfopen_s(&file, path, L"r") != 0 || file == nullptr) {
        if (_wfopen_s(&file, path, L"w") == 0 && file != nullptr) {
            std::fputs(kDefaultSettings, file);
            std::fclose(file);
        }
        return;
    }
    char line[256];
    while (std::fgets(line, sizeof(line), file) != nullptr) {
        char key[64], value[64];
        if (sscanf_s(line, " %63[^=; \t] = %63s", key, static_cast<unsigned>(sizeof(key)), value,
                     static_cast<unsigned>(sizeof(value))) == 2 &&
            std::strcmp(key, "include_moving_cars") == 0)
            g_mod.moving_cars = _stricmp(value, "true") == 0 || std::strcmp(value, "1") == 0;
    }
    std::fclose(file);
}

void VISE_CALL on_tick(void*, double dt_seconds)
{
    g_mod.clock += dt_seconds;
    g_mod.since_check += dt_seconds;
    if (g_mod.held_off > 0.0)
        g_mod.held_off -= dt_seconds;
    if (g_mod.since_check < kCheckSeconds)
        return;
    g_mod.since_check = 0.0;

    uintptr_t ped = 0, anim = 0, owner = 0;
    uint32_t index = 0;
    if (safe_read(g_mod.base + kPlayerPedRva, ped) && safe_read(ped + 0x9Cu, index)) {
        anim = component(index, 0x0Cu);
        owner = component(index, 0x2Cu);
    }
    if (anim == 0u)
        return;
    const uintptr_t params = anim + 0x40u;

    if (!g_mod.tag_on && tag_set(params))
        return;

    bool open = true;
    const R2 r2 = r2_state();
    if (r2 != R2::Dancing && !dancing(owner)) {
        Gate gate = Gate::Contested;
        if (r2 == R2::Fighting)
            g_mod.held_off = kFightHoldOffSeconds;
        else if (r2 == R2::Free)
            gate = groove_gate(ped);
        if (gate == Gate::Contested && g_mod.held_off < kHoldOffSeconds)
            g_mod.held_off = kHoldOffSeconds;
        open = gate == Gate::Open && g_mod.held_off <= 0.0;
    }
    if (open) {
        if (write_tag(params, true))
            g_mod.tag_on = true;
    } else if (g_mod.tag_on && write_tag(params, false)) {
        g_mod.tag_on = false;
    }
}

} // namespace

VISE_PLUGIN_ENTRY(const vise_host_api_v1* host, vise_plugin_info_v1* info)
{
    const vise::Host api(host);
    if (const auto status = api.check(); status != VISE_OK)
        return status;
    if (g_mod.host)
        return VISE_ERR_ALREADY_REGISTERED;
    if (const auto status = vise::fill_info(info, "GrooveAnywhere", "1.3.0", "realdegrees"); status != VISE_OK)
        return status;
    g_mod.host = api;
    load_settings();

    vise_target_image_info_v1 image{};
    image.size = sizeof(image);
    if (!api.has_hooks() || !api.has_natives() || api.target_image(&image) != VISE_OK || image.base_address == 0u) {
        api.log(VISE_LOG_WARN, "grooveanywhere: no hooks, natives or game image; inactive");
        return VISE_OK;
    }
    g_mod.base = static_cast<uintptr_t>(image.base_address);
    const auto* dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(g_mod.base);
    const auto* nt = reinterpret_cast<const IMAGE_NT_HEADERS64*>(g_mod.base + dos->e_lfanew);
    if (nt->FileHeader.TimeDateStamp != 0x6AF783D4u) {
        api.log(VISE_LOG_WARN, "grooveanywhere: not game build 1.0.2.1; inactive");
        return VISE_OK;
    }
    const auto matches = [](uint64_t rva, const uint8_t* bytes, size_t size) {
        return std::memcmp(reinterpret_cast<const void*>(g_mod.base + rva), bytes, size) == 0;
    };
    if (!matches(kSetParamRva, kSetParamStart, sizeof(kSetParamStart)) ||
        !matches(kGrappleRefusalRva, kGrappleRefusalStart, sizeof(kGrappleRefusalStart)) ||
        !matches(kHasTagRva, kSetParamStart, sizeof(kSetParamStart)) ||
        !matches(kEntityHandleRva, kEntityHandleStart, sizeof(kEntityHandleStart))) {
        api.log(VISE_LOG_WARN, "grooveanywhere: game code not found; inactive");
        return VISE_OK;
    }
    g_mod.set_param = reinterpret_cast<SetParam*>(g_mod.base + kSetParamRva);

    vise_handle_t handle{};
    if (const auto status = api.register_hook(kBlockReasonRva, &block_reason_detour, &g_mod.block_reason, &handle,
                                              kBlockReasonStart);
        status != VISE_OK) {
        char line[96];
        std::snprintf(line, sizeof(line), "grooveanywhere: hook failed (status %d); inactive",
                      static_cast<int>(status));
        api.log(VISE_LOG_WARN, line);
        return VISE_OK;
    }
    (void)api.register_tick(&on_tick, nullptr, &g_mod.tick);
    api.log(VISE_LOG_INFO, "grooveanywhere: ready");
    return VISE_OK;
}

VISE_PLUGIN_SHUTDOWN(const vise_host_api_v1* host)
{
    if (g_mod.host.get() != host)
        return;
    (void)g_mod.host.unregister_tick(g_mod.tick);
    g_mod.tick = {};
    g_mod.host = vise::Host(nullptr);
}
