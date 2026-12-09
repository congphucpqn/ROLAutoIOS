#pragma once

// DK Farmer Auto Build (Level 1-160).
// Requirements and item stats are read dynamically from the game client's MuItem.
// The normal shop, item-move, pet, orb-learn, Q150, and MU Helper routines execute the actions.
enum class DkWeaponTier {
    Starter = 0,
    SerpentSpear = 1,
    GreatScythe = 2,
    BillOfBalrog = 3,
    CrystalMorningStar = 4,
    CrystalSword = 5
};

static Il2CppClass *(*s_dkObjGetClass)(void *) = nullptr;

static bool rolIsHeroTwoHandedPath(ROLSettings *cfg);
static bool rolEvaluateDkImpalePreferred(void *self, void *login, ROLSettings *cfg);
static bool rolWantsGroundDropForAllClasses(void *self, void *login, ROLSettings *cfg, void *muItem, int type);

static inline bool isValidMuItemObject(void *ptr) {
    if ((uintptr_t)ptr < 0x100000000 || s_muItemIsValueType || !s_itemClass) return false;
    if (!s_dkObjGetClass) {
        s_dkObjGetClass = (Il2CppClass *(*)(void *))dlsym(RTLD_DEFAULT, "il2cpp_object_get_class");
    }
    if (s_dkObjGetClass) {
        try {
            if (s_dkObjGetClass(ptr) != s_itemClass) return false;
        } catch (...) {
            return false;
        }
    }
    return true;
}

struct DkItemValue {
    uint32_t (*getter)(void *) = nullptr;
    size_t offset = 0;
    int bytes = 0;
    bool isSigned = false;

    bool resolved() const { return getter != nullptr || offset != 0; }

    int read(void *item, int unavailable = -1) const {
        if (!isValidMuItemObject(item)) return unavailable;
        uint32_t value = 0;
        try {
            @try {
                if (getter) {
                    value = getter(item);
                } else if (offset && bytes > 0 && bytes <= 4 &&
                           (s_muItemInstanceSize == 0 || offset + (size_t)bytes <= (size_t)s_muItemInstanceSize)) {
                    memcpy(&value, (const void *)((uintptr_t)item + offset), bytes);
                } else {
                    return unavailable;
                }
            } @catch (id ex) {
                return unavailable;
            }
        } catch (...) {
            return unavailable;
        }
        if (bytes == 1) return isSigned ? (int)(int8_t)value : (uint8_t)value;
        if (bytes == 2) return isSigned ? (int)(int16_t)value : (uint16_t)value;
        return (int32_t)value;
    }
};

static DkItemValue s_dkDefense, s_dkMinDamage, s_dkMaxDamage;
static DkItemValue s_dkReqStr, s_dkReqAgi, s_dkReqEne, s_dkReqVit, s_dkReqLvl;
static DkItemValue s_dkWeaponSkill, s_dkTwoHands, s_dkBuyPrice, s_dkWidth, s_dkHeight;

static void resolveDkItemValues(Il2CppClass *itemClass) {
    auto typeCode = (int (*)(const void *))dlsym(RTLD_DEFAULT, "il2cpp_type_get_type");
    auto returnType = (const void *(*)(const MethodInfo *))dlsym(RTLD_DEFAULT, "il2cpp_method_get_return_type");
    if (!typeCode || !itemClass) return;
    auto setType = [typeCode](DkItemValue &value, const void *type) {
        int code = type ? typeCode(type) : -1;
        if (code == 2) { // IL2CPP BOOLEAN
            value.bytes = 1;
            value.isSigned = false;
            return true;
        }
        if (code < 4 || code > 9) return false; // IL2CPP I1/U1, I2/U2, I4/U4
        value.bytes = 1 << ((code - 4) / 2);
        value.isSigned = (code % 2 == 0);
        return true;
    };
    auto resolve = [&](DkItemValue &value, std::initializer_list<const char *> names) {
        for (const char *name : names) {
            NSString *property = [NSString stringWithUTF8String:name];
            const MethodInfo *method = p_il2cpp_class_get_method_from_name(
                itemClass, [[@"get_" stringByAppendingString:property] UTF8String], 0);
            if (method && *(void **)method && returnType && setType(value, returnType(method))) {
                value.getter = (uint32_t (*)(void *))(*(void **)method);
                return;
            }
            FieldInfo *field = p_il2cpp_class_get_field_from_name(itemClass, name);
            if (!field) {
                NSString *backing = [NSString stringWithFormat:@"<%@>k__BackingField", property];
                field = p_il2cpp_class_get_field_from_name(itemClass, backing.UTF8String);
            }
            if (field && p_il2cpp_field_get_type && p_il2cpp_field_get_offset(field) >= 0x10 &&
                setType(value, p_il2cpp_field_get_type(field))) {
                value.offset = p_il2cpp_field_get_offset(field);
                return;
            }
        }
    };
    resolve(s_dkDefense, {"TotalDefense", "EffectiveDefense", "Defense", "Defence", "DefenseValue", "Def", "_defense"});
    resolve(s_dkMinDamage, {"DamageMin", "MinDamage", "MinDmg", "DmgMin", "AttackMin", "MinAttack", "MinAttackDamage", "_damageMin"});
    resolve(s_dkMaxDamage, {"DamageMax", "MaxDamage", "MaxDmg", "DmgMax", "AttackMax", "MaxAttack", "MaxAttackDamage", "_damageMax"});
    resolve(s_dkReqStr, {"RequireStrength", "RequiredStrength", "ReqStrength", "ReqStr", "_requireStrength"});
    resolve(s_dkReqAgi, {"RequireDexterity", "RequiredDexterity", "ReqDexterity", "RequireAgility", "RequiredAgility", "ReqAgi", "_requireDexterity"});
    resolve(s_dkReqEne, {"RequireEnergy", "RequiredEnergy", "ReqEnergy", "ReqEne", "_requireEnergy"});
    resolve(s_dkReqVit, {"RequireVitality", "RequiredVitality", "ReqVitality", "ReqVit", "_requireVitality"});
    resolve(s_dkReqLvl, {"RequireLevel", "RequiredLevel", "ReqLevel", "ReqLvl", "_requireLevel"});
    resolve(s_dkWeaponSkill, {"SkillID", "SkillId", "Skill", "SkillNumber", "WeaponSkill", "WeaponSkillId", "_skillId"});
    resolve(s_dkTwoHands, {"TwoHand", "TwoHands", "IsTwoHand", "TwoHanded", "IsTwoHanded", "TwoHandWeapon", "_twoHand"});
    resolve(s_dkBuyPrice, {"BuyPrice", "BuyMoney", "ShopPrice", "Price", "Money", "Zen", "_price"});
    resolve(s_dkWidth, {"Width", "ItemWidth", "_width"});
    resolve(s_dkHeight, {"Height", "ItemHeight", "_height"});

    ROL_Log(@"[ROL DK Farmer] Resolved MuItem values: def=%d dmg=%d/%d req=%d/%d/%d/%d/%d sk=%d 2h=%d price=%d dim=%d/%d",
            s_dkDefense.resolved(), s_dkMinDamage.resolved(), s_dkMaxDamage.resolved(),
            s_dkReqStr.resolved(), s_dkReqAgi.resolved(), s_dkReqVit.resolved(),
            s_dkReqEne.resolved(), s_dkReqLvl.resolved(), s_dkWeaponSkill.resolved(),
            s_dkTwoHands.resolved(), s_dkBuyPrice.resolved(), s_dkWidth.resolved(), s_dkHeight.resolved());
}

static inline bool isDkBuildClassGear(int category, int subtype) {
    if (category < 0 || subtype < 0) return false;
    if (category == 0) {
        // Exclude Magic Gladiator-only swords (Thunder Blade 18, Dark Reign 21, Explosion 23, Sword Dancer 25, Imperial 28, Rune Blade 31).
        if (subtype == 18 || subtype == 21 || subtype == 23 || subtype == 25 || subtype == 28 || subtype == 31) {
            return false;
        }
        return true;
    }
    if (category == 1) return subtype <= 8; // Axes
    if (category == 2) return subtype <= 6; // DK Maces only (Mace 0..Chaos Dragon Axe 6; exclude Elf Elemental Mace 7 & DL Scepters 8+)
    if (category == 3) return subtype <= 10; // Spears
    if (category >= 7 && category <= 11) {
        return getDkShopArmorTier(subtype) > 0;
    }
    return false;
}

struct DkGear {
    int type = -1;
    int str = 0, agi = 0, vit = 0, ene = 0, level = 0;
    int itemLevel = 0;
    int defense = -1, damage = -1, quality = 0, skillId = -1;
    int price = -1, width = 0, height = 0;
    bool skill = false, luck = false, excellent = false, twoHands = false;
    bool eligible = false;
    int option = 0;
    DkWeaponTier tier = DkWeaponTier::Starter;

    int category() const { return type < 0 ? -1 : type / 512; }
    int subtype() const { return type < 0 ? -1 : type % 512; }
    bool kriss() const { return type == 0; }
    bool blade() const { return category() == 0 && subtype() == 5; }
    bool oneHandSword() const { return eligible && category() == 0 && !twoHands && !kriss(); }
    bool isBladeOrStronger1H() const {
        return oneHandSword() && (blade() || subtype() >= 8 || excellent || itemLevel >= 6);
    }
    bool spear() const { return category() == 3; }
    bool mainWeapon() const {
        return eligible && skill && category() >= 0 && category() <= 3 &&
               (category() == 0 || twoHands || tier != DkWeaponTier::Starter) && !kriss();
    }
    bool scale() const {
        return eligible && category() >= 7 && category() <= 11 && subtype() == 6 && luck && option > 0;
    }
    int fallbackDefense() const {
        if (category() < 7 || category() > 11) return 0;
        return getDkShopArmorTier(subtype()) * 15 + itemLevel * 3 + option * 4 + (excellent ? 12 : 0);
    }
};

struct DkInventory {
    void **items = nullptr;
    uint32_t count = 0;
    int str = 0, agi = 0, vit = 0, ene = 0, level = 0;

    DkInventory(void *login, ROLSettings *cfg) {
        if ((uintptr_t)login < 0x100000000 || !g_offset_invSlots) return;
        uintptr_t inv = *(uintptr_t *)((uintptr_t)login + g_offset_invSlots);
        if (inv < 0x100000000) return;
        count = getUnlockedInvSlotLimit(login, *(uint32_t *)(inv + 0x18));
        if (count < 12) return;
        items = (void **)(inv + 0x20);
        str = *(int32_t *)((uintptr_t)login + (g_offset_login_str ?: 0x4d4));
        agi = *(int32_t *)((uintptr_t)login + (g_offset_login_agi ?: 0x4d8));
        vit = g_offset_login_vit ? *(int32_t *)((uintptr_t)login + g_offset_login_vit) : 25;
        ene = *(int32_t *)((uintptr_t)login + (g_offset_login_ene ?: 0x4e0));
        level = (int)cfg.heroLevel;
    }

    bool canPlan(const DkGear &item) const {
        return item.eligible && item.vit <= vit && item.ene <= ene && item.level <= 160;
    }
    bool canEquip(const DkGear &item) const {
        return canPlan(item) && item.level <= level && item.str <= str && item.agi <= agi;
    }
    int missing(const DkGear &item) const {
        return MAX(item.str - str, 0) + MAX(item.agi - agi, 0);
    }
};

static DkWeaponTier getDkWeaponTier(int type, NSString *name) {
    NSString *folded = name ? [name stringByFoldingWithOptions:NSDiacriticInsensitiveSearch | NSCaseInsensitiveSearch
                                                       locale:[NSLocale localeWithLocaleIdentifier:@"en_US_POSIX"]] : nil;
    if (folded.length > 0) {
        if ([folded containsString:@"crystal sword"] || [folded containsString:@"kiem pha le"]) return DkWeaponTier::CrystalSword;
        if ([folded containsString:@"crystal morning star"] || [folded containsString:@"chuy pha le"]) return DkWeaponTier::CrystalMorningStar;
        if ([folded containsString:@"bill of balrog"] || [folded containsString:@"balrog"]) return DkWeaponTier::BillOfBalrog;
        if ([folded containsString:@"great scythe"] || [folded containsString:@"luoi hai"]) return DkWeaponTier::GreatScythe;
        if ([folded containsString:@"serpent spear"] || [folded containsString:@"giao ran"] || [folded containsString:@"thuong ran"]) return DkWeaponTier::SerpentSpear;
    }
    if (type == 2 * 512 + 5) return DkWeaponTier::CrystalSword;
    if (type == 2 * 512 + 4) return DkWeaponTier::CrystalMorningStar;
    if (type == 3 * 512 + 9) return DkWeaponTier::BillOfBalrog;
    if (type == 3 * 512 + 8) return DkWeaponTier::GreatScythe;
    if (type == 3 * 512 + 4) return DkWeaponTier::SerpentSpear;
    return DkWeaponTier::Starter;
}

static DkGear readDkGear(void *muItem, void *packet = nullptr) {
    DkGear item;
    if (!isValidMuItemObject(muItem)) return item;
    try {
        @try {
            uintptr_t address = (uintptr_t)muItem;
            item.type = *(int16_t *)(address + 0x10);
            int category = item.category(), subtype = item.subtype();
            if (category < 0 || (category > 3 && (category < 7 || category > 11))) return item;
            if (!isDkBuildClassGear(category, subtype)) return item;
            NSString *name = getItemDisplayName(muItem);
            const uint8_t *raw = ((uintptr_t)packet >= 0x100000000) ? ((const uint8_t *)packet + 0x20) : nullptr;
            int flags = raw ? raw[1] : *(uint8_t *)(address + 0x12);
            int level = MuItem_GetLevel ? MuItem_GetLevel(muItem) : ((flags >> 3) & 15);
            item.itemLevel = level;
            item.skill = MuItem_GetHasSkillOption ? MuItem_GetHasSkillOption(muItem) : ((flags & 0x80) != 0);
            item.luck = MuItem_GetHasLuckOption ? MuItem_GetHasLuckOption(muItem) : ((flags & 4) != 0);
            item.option = MuItem_GetOption3 ? MuItem_GetOption3(muItem) : ((flags & 3) + ((raw && (raw[3] & 0x40)) ? 4 : 0));
            uint8_t excellent = MuItem_GetExcellentFlags ? MuItem_GetExcellentFlags(muItem) : (raw ? (raw[3] & 0x3f) : 0);
            item.excellent = excellent != 0;
            bool safeRawReq = (s_muItemInstanceSize >= 0x6c);
            item.str = s_dkReqStr.resolved() ? s_dkReqStr.read(muItem, safeRawReq ? *(int32_t *)(address + 0x54) : 0) : (safeRawReq ? *(int32_t *)(address + 0x54) : 0);
            item.agi = s_dkReqAgi.resolved() ? s_dkReqAgi.read(muItem, safeRawReq ? *(int32_t *)(address + 0x58) : 0) : (safeRawReq ? *(int32_t *)(address + 0x58) : 0);
            item.ene = s_dkReqEne.resolved() ? s_dkReqEne.read(muItem, safeRawReq ? *(int32_t *)(address + 0x5c) : 0) : (safeRawReq ? *(int32_t *)(address + 0x5c) : 0);
            item.vit = s_dkReqVit.read(muItem, 0);
            item.level = s_dkReqLvl.resolved() ? s_dkReqLvl.read(muItem, safeRawReq ? *(int32_t *)(address + 0x68) : 0) : (safeRawReq ? *(int32_t *)(address + 0x68) : 0);
            item.price = s_dkBuyPrice.read(muItem, -1);
            item.width = s_dkWidth.read(muItem, 0);
            item.height = s_dkHeight.read(muItem, 0);
            item.eligible = item.str >= 0 && item.agi >= 0 && item.ene >= 0 && item.vit >= 0 && item.level >= 0;
            if (category <= 3) {
                item.tier = getDkWeaponTier(item.type, name);
                bool defaultTwoHands = isWeaponTwoHanded(category, subtype) || item.tier != DkWeaponTier::Starter;
                item.twoHands = s_dkTwoHands.read(muItem, defaultTwoHands ? 1 : 0) != 0;
                int min = s_dkMinDamage.read(muItem), max = s_dkMaxDamage.read(muItem);
                if (min >= 0 && max >= min) item.damage = min + max;
                item.skillId = item.skill ? s_dkWeaponSkill.read(muItem) : -1;
            } else {
                item.defense = s_dkDefense.read(muItem);
            }
            item.quality = calculateClassItemQualityScore(category, subtype, level,
                                                           item.defense > 0 ? item.defense : 0,
                                                           item.damage > 0 ? item.damage : 0,
                                                           excellent, item.luck, item.option, false, @"Dark Knight");
        } @catch (id ex) {}
    } catch (...) {}
    return item;
}

static DkGear readDkGearPacket(void *packet) {
    int16_t type = (uintptr_t)packet >= 0x100000000 ? getItemTypeFromByteObj(packet) : -1;
    if (type < 0) return {};
    if (!s_muItemIsValueType && MuItem_FromPacket && isCurrentThreadIl2CppAttached() &&
        (type < 4 * 512 || (type >= 7 * 512 && type < 12 * 512))) {
        try {
            @try {
                void *muItem = MuItem_FromPacket(packet, 0);
                if (isValidMuItemObject(muItem)) {
                    DkGear item = readDkGear(muItem, packet);
                    if (item.type == type) return item;
                }
            } @catch (id ex) {}
        } catch (...) {}
    }
    DkGear item;
    item.type = type;
    item.twoHands = isWeaponTwoHanded(type / 512, type % 512);
    item.excellent = (((const uint8_t *)packet)[0x23] & 0x3f) != 0;
    return item;
}

// Probe the real base requirements of a progression weapon directly from the client's MuItem database.
static DkGear probeDkProgressionWeapon(void *templateByteObj, DkWeaponTier tier) {
    static DkGear s_cached[6];
    static bool s_probed[6] = {};
    int idx = (int)tier;
    if (idx <= 0 || idx > 5) return {};
    if (s_probed[idx]) return s_cached[idx];
    if (s_muItemIsValueType || !MuItem_FromPacket || !isCurrentThreadIl2CppAttached() || (uintptr_t)templateByteObj < 0x100000000) return {};

    static constexpr int kTierCat[6] = {0, 3, 3, 3, 2, 2};
    static constexpr int kTierSub[6] = {0, 4, 8, 9, 4, 5};
    auto objClassFn = (Il2CppClass *(*)(void *))dlsym(RTLD_DEFAULT, "il2cpp_object_get_class");
    auto elemClassFn = (Il2CppClass *(*)(Il2CppClass *))dlsym(RTLD_DEFAULT, "il2cpp_class_get_element_class");
    auto arrayNewFn = (void *(*)(Il2CppClass *, uintptr_t))dlsym(RTLD_DEFAULT, "il2cpp_array_new");
    if (!objClassFn || !elemClassFn || !arrayNewFn) return {};

    s_probed[idx] = true;
    try {
        @try {
            Il2CppClass *arrCls = objClassFn(templateByteObj);
            Il2CppClass *elemCls = arrCls ? elemClassFn(arrCls) : nullptr;
            if (!elemCls) return {};
            void *probeArr = arrayNewFn(elemCls, 32);
            if ((uintptr_t)probeArr < 0x100000000) return {};

            int cat = kTierCat[idx], sub = kTierSub[idx];
            uint8_t *raw = (uint8_t *)((uintptr_t)probeArr + 0x20);
            memset(raw, 0, 32);
            raw[0] = (uint8_t)(sub & 0xFF);
            raw[1] = 0x80; // Skill bit, +0
            raw[2] = 255;  // Full durability
            raw[3] = (uint8_t)(((sub >> 8) & 1) << 7);
            raw[5] = (uint8_t)((cat & 0x0F) << 4);

            void *muItem = MuItem_FromPacket(probeArr, 0);
            if (isValidMuItemObject(muItem)) {
                DkGear probed = readDkGear(muItem, probeArr);
                if (probed.eligible && probed.tier == tier) {
                    s_cached[idx] = probed;
                    ROL_Log(@"[ROL DK Farmer] Probed weapon tier=%d (%d:%d): reqStr=%d reqAgi=%d reqVit=%d reqEne=%d reqLvl=%d dmg=%d 2H=%d",
                            idx, cat, sub, probed.str, probed.agi, probed.vit, probed.ene, probed.level, probed.damage, (int)probed.twoHands);
                }
            }
        } @catch (id ex) {}
    } catch (...) {}
    return s_cached[idx];
}

static bool isBetterDkWeapon(const DkGear &candidate, const DkGear &current, bool preferTwoHands = false) {
    if (!candidate.mainWeapon()) return false;
    if (!current.mainWeapon()) return true;
    // Always follow the weapon upgrade path: Starter < Serpent Spear < Great Scythe < Bill of Balrog < Crystal Morning Star < Crystal Sword.
    if (candidate.tier != current.tier) return candidate.tier > current.tier;
    // Within the same tier: never replace Excellent with normal.
    if (current.excellent && !candidate.excellent) return false;
    // Starter tier: respect character's random weapon path (1H + Kriss vs 2H).
    if (candidate.tier == DkWeaponTier::Starter && candidate.twoHands != current.twoHands) {
        return preferTwoHands ? candidate.twoHands : !candidate.twoHands;
    }
    if (candidate.excellent && !current.excellent) {
        if (candidate.tier != DkWeaponTier::Starter) return true;
        if (candidate.damage >= 0 && current.damage >= 0) return candidate.damage >= current.damage;
        return true;
    }
    if (candidate.damage >= 0 && current.damage >= 0 && candidate.damage != current.damage) {
        return candidate.damage > current.damage;
    }
    if (candidate.option != current.option && candidate.itemLevel == current.itemLevel && candidate.type == current.type) {
        return candidate.option > current.option;
    }
    return candidate.quality > current.quality;
}

static bool isBetterDkOffhandSword(const DkGear &candidate, const DkGear &current, int heroLevel) {
    if (!candidate.oneHandSword()) return false;
    if (current.type < 0) return true;
    // Từ Lv 20+ (sang Devias đánh 2 kiếm 1 tay): bất kỳ kiếm 1 tay nào (nhất là Blade) luôn hơn Kriss!
    if (current.kriss()) return (heroLevel >= 20 || candidate.blade() || candidate.excellent || candidate.subtype() >= 8);
    if (!current.oneHandSword()) return true;
    if (current.excellent && !candidate.excellent) return false;
    if (candidate.excellent && !current.excellent) {
        if (candidate.damage >= 0 && current.damage >= 0) return candidate.damage >= current.damage;
        return true;
    }
    if (candidate.damage >= 0 && current.damage >= 0 && candidate.damage != current.damage) {
        return candidate.damage > current.damage;
    }
    if (candidate.blade() && !current.blade() && current.subtype() < 8) return true;
    if (candidate.option != current.option && candidate.itemLevel == current.itemLevel && candidate.type == current.type) {
        return candidate.option > current.option;
    }
    return candidate.quality > current.quality;
}

static bool isBetterDkArmor(const DkGear &candidate, const DkGear &current) {
    if (!candidate.eligible || candidate.category() < 7 || candidate.category() > 11) return false;
    // Never replace Excellent armor with normal armor.
    if (current.excellent && !candidate.excellent) return false;
    // Equip class-matching Excellent armor immediately once points allow.
    if (candidate.excellent && !current.excellent) return true;
    // Normal armor: only equip/replace if it has Luck and increases total Defense.
    if (!candidate.excellent && !candidate.luck) return false;
    if (current.type < 0) return true;
    if (candidate.defense >= 0 && current.defense >= 0) {
        if (candidate.defense != current.defense) return candidate.defense > current.defense;
        if (candidate.option != current.option) return candidate.option > current.option;
        if (candidate.excellent && current.excellent) return candidate.quality > current.quality;
        if (candidate.scale() && !current.luck) return true;
        return false;
    }
    int candDef = candidate.fallbackDefense(), curDef = current.fallbackDefense();
    if (candDef != curDef) return candDef > curDef;
    if (candidate.excellent && current.excellent) return candidate.quality > current.quality;
    if (candidate.scale() && !current.luck) return true;
    return false;
}

static bool isDkUniriaAllowed(void *self) {
    int map = getCurrentMapIndex(self);
    return map >= 0 && map != 7 && map != 8 && map != 10;
}

static bool getDkPShopSlotRange(void *login, uint32_t totalSlots, uint32_t *outStart, uint32_t *outEnd) {
    if (outStart) *outStart = 0;
    if (outEnd) *outEnd = 0;
    if (totalSlots >= 236) {
        if (outStart) *outStart = 204;
        if (outEnd) *outEnd = 236;
        return true;
    }
    if (totalSlots >= 108) {
        uint32_t bagEnd = getUnlockedInvSlotLimit(login, totalSlots);
        uint32_t start = totalSlots - 32;
        if (start >= bagEnd) {
            if (outStart) *outStart = start;
            if (outEnd) *outEnd = totalSlots;
            return true;
        }
    }
    return false;
}

static int countDkPShopItem(void *login, int type, bool activeDurOnly) {
    if ((uintptr_t)login < 0x100000000 || !g_offset_invSlots) return 0;
    uintptr_t inv = *(uintptr_t *)((uintptr_t)login + g_offset_invSlots);
    if (inv < 0x100000000) return 0;
    uint32_t totalSlots = *(uint32_t *)(inv + 0x18);
    uint32_t pStart = 0, pEnd = 0;
    if (!getDkPShopSlotRange(login, totalSlots, &pStart, &pEnd)) return 0;
    void **items = (void **)(inv + 0x20);
    int total = 0;
    for (uint32_t s = pStart; s < pEnd; ++s) {
        void *item = items[s];
        if ((uintptr_t)item < 0x100000000) continue;
        if (getItemTypeFromByteObj(item) != type) continue;
        if (activeDurOnly && ((const uint8_t *)item)[0x22] == 0) continue;
        ++total;
    }
    return total;
}

static int findDkEmptyPShop1x1Slot(void *login) {
    if ((uintptr_t)login < 0x100000000 || !g_offset_invSlots) return -1;
    uintptr_t inv = *(uintptr_t *)((uintptr_t)login + g_offset_invSlots);
    if (inv < 0x100000000) return -1;
    uint32_t totalSlots = *(uint32_t *)(inv + 0x18);
    uint32_t pStart = 0, pEnd = 0;
    if (!getDkPShopSlotRange(login, totalSlots, &pStart, &pEnd)) return -1;
    void **items = (void **)(inv + 0x20);

    bool occ[4][8];
    memset(occ, 0, sizeof(occ));
    for (uint32_t s = pStart; s < pEnd; ++s) {
        void *item = items[s];
        if ((uintptr_t)item < 0x100000000) continue;
        int16_t t = getItemTypeFromByteObj(item);
        if (t < 0) continue;
        int idx = (int)(s - pStart);
        int r = idx / 8, c = idx % 8;
        int w = 1, h = 1;
        int cat = t / 512, sub = t % 512;
        if (cat <= 3) {
            w = isWeaponTwoHanded(cat, sub) ? 2 : 1;
            h = (cat == 0 && sub == 0) ? 2 : (isWeaponTwoHanded(cat, sub) ? 4 : 3);
        } else if (cat == 4 || cat == 5 || cat == 6) {
            w = 2; h = 3;
        } else if (cat >= 7 && cat <= 11) {
            w = 2; h = (cat == 8) ? 3 : 2;
        } else if (cat == 12 && (sub <= 6 || (sub >= 36 && sub <= 43) || (sub >= 49 && sub <= 53))) {
            w = 4; h = 3;
        }
        if (!s_muItemIsValueType && MuItem_FromPacket && isCurrentThreadIl2CppAttached() && s_dkWidth.resolved() && s_dkHeight.resolved()) {
            try {
                @try {
                    void *mu = MuItem_FromPacket(item, 0);
                    if (isValidMuItemObject(mu)) {
                        int mw = s_dkWidth.read(mu, 0), mh = s_dkHeight.read(mu, 0);
                        if (mw >= 1 && mw <= 4) w = mw;
                        if (mh >= 1 && mh <= 4) h = mh;
                    }
                } @catch (id ex) {}
            } catch (...) {}
        }
        for (int dr = 0; dr < h && r + dr < 4; ++dr) {
            for (int dc = 0; dc < w && c + dc < 8; ++dc) {
                occ[r + dr][c + dc] = true;
            }
        }
    }
    for (int r = 0; r < 4; ++r) {
        for (int c = 0; c < 8; ++c) {
            if (!occ[r][c]) return (int)(pStart + (uint32_t)(r * 8 + c));
        }
    }
    return -1;
}

static void manageDkBuildPetsAndPShop(void *self, void *login, ROLSettings *cfg, NSTimeInterval now) {
    if (!self || (uintptr_t)login < 0x100000000 || !cfg || !MuLoginClient_SendItemMove || !g_offset_invSlots) return;
    if (g_botState == ROLBotStateBuyingGear || g_botState == ROLBotStateBuyingSupplies ||
        g_botState == ROLBotStateDoingPostQuestTrade || g_botState == ROLBotStateStashingVault) return;
    if ((MuLoginClient_get_ShopOpen && MuLoginClient_get_ShopOpen(login)) ||
        (MuLoginClient_get_VaultOpen && MuLoginClient_get_VaultOpen(login)) ||
        (MuLoginClient_get_TradeOpen && MuLoginClient_get_TradeOpen(login))) return;

    static NSTimeInterval s_lastDkPetAct = 0;
    static NSTimeInterval s_dkPShopBackoffUntil = 0;
    static NSTimeInterval s_dkLastPShopMoveAt = 0;
    static int s_dkLastPShopDst = -1;
    static int s_dkPShopFailStreak = 0;
    static int s_dkLastPetMoveSrc = -1;
    static NSTimeInterval s_dkLastPetMoveAt = 0;
    static NSTimeInterval s_dkPetBlacklistUntil[256] = {};
    static int s_dkPetFailCnt[256] = {};
    static int s_dkLastPetMap = -1;

    int curMap = getCurrentMapIndex(self);
    if (curMap != s_dkLastPetMap) {
        s_dkLastPetMap = curMap;
        memset(s_dkPetFailCnt, 0, sizeof(s_dkPetFailCnt));
        memset(s_dkPetBlacklistUntil, 0, sizeof(s_dkPetBlacklistUntil));
        s_dkLastPetMoveSrc = -1;
    }

    if (s_dkLastPShopDst >= 0 && s_lastItemMoveResultTime >= s_dkLastPShopMoveAt &&
        (s_lastItemMoveResultTime - s_dkLastPShopMoveAt) < 3.0) {
        if (s_lastItemMoveFailed) {
            s_dkPShopFailStreak++;
            if (s_dkPShopFailStreak >= 2) {
                s_dkPShopBackoffUntil = now + 60.0;
                ROL_Log(@"[ROL DK Pet] PShop move rejected %d times -> backoff 60s.", s_dkPShopFailStreak);
                s_dkPShopFailStreak = 0;
            }
        } else {
            s_dkPShopFailStreak = 0;
        }
        s_dkLastPShopDst = -1;
    }
    if (s_dkLastPetMoveSrc >= 0 && s_dkLastPetMoveSrc < 256 &&
        s_lastItemMoveResultTime >= s_dkLastPetMoveAt && (s_lastItemMoveResultTime - s_dkLastPetMoveAt) < 3.0) {
        if (s_lastItemMoveFailed) {
            s_dkPetFailCnt[s_dkLastPetMoveSrc]++;
            if (s_dkPetFailCnt[s_dkLastPetMoveSrc] >= 2) {
                s_dkPetBlacklistUntil[s_dkLastPetMoveSrc] = now + 180.0;
                s_dkPetFailCnt[s_dkLastPetMoveSrc] = 0;
            }
        } else {
            s_dkPetFailCnt[s_dkLastPetMoveSrc] = 0;
        }
        s_dkLastPetMoveSrc = -1;
    }

    if (now - s_lastDkPetAct < 1.15) return;

    uintptr_t inv = *(uintptr_t *)((uintptr_t)login + g_offset_invSlots);
    if (inv < 0x100000000) return;
    uint32_t totalSlots = *(uint32_t *)(inv + 0x18);
    uint32_t bagEnd = getUnlockedInvSlotLimit(login, totalSlots);
    if (bagEnd <= 12) return;
    void **items = (void **)(inv + 0x20);
    uint32_t pStart = 0, pEnd = 0;
    bool pshopReady = (cfg.heroLevel >= 6 && now >= s_dkPShopBackoffUntil &&
                       getDkPShopSlotRange(login, totalSlots, &pStart, &pEnd));

    auto moveItem = [&](int src, int dst, bool toPShop, bool toSlot8) {
        s_lastDkPetAct = now;
        if (toPShop) {
            s_dkLastPShopMoveAt = now;
            s_dkLastPShopDst = dst;
        }
        if (toSlot8) {
            s_dkLastPetMoveAt = now;
            s_dkLastPetMoveSrc = src;
        }
        emitCorrelatedHumanInput(2, 0.0f, 0.0f);
        MuLoginClient_SendItemMove(login, src, dst);
        if (toSlot8 || src == 8) invalidateOwnedSkillScan();
    };

    // Inspect Slot 8 and equipped main weapon.
    DkGear main = readDkGearPacket(items[0]);
    void *slot8 = items[8];
    int16_t slot8Type = ((uintptr_t)slot8 >= 0x100000000) ? getItemTypeFromByteObj(slot8) : -1;
    int slot8Dur = (slot8Type >= 0) ? (int)((const uint8_t *)slot8)[0x22] : 0;
    bool hasSlot8Item = (slot8Type >= 0);
    bool ridingUniria = (slot8Type == 13 * 512 + 2 && slot8Dur > 0);
    bool ridingSatan = (slot8Type == 13 * 512 + 1 && slot8Dur > 0);

    bool targetNoHorn = [cfg.currentMapName containsString:@"Atlans"] || [cfg.targetMapName containsString:@"Atlans"] ||
                        [cfg.currentMapName localizedCaseInsensitiveContainsString:@"Tarkan"] ||
                        [cfg.targetMapName localizedCaseInsensitiveContainsString:@"Tarkan"] ||
                        [cfg.currentMapName localizedCaseInsensitiveContainsString:@"Icarus"] ||
                        [cfg.targetMapName localizedCaseInsensitiveContainsString:@"Icarus"];
    bool uniriaAllowedMap = isDkUniriaAllowed(self) && !targetNoHorn;
    bool hasImpaleWeapon = main.mainWeapon() && main.spear();
    bool knowsImpale = (GameBootstrap_SkillIndexOf && GameBootstrap_SkillIndexOf(self, 47) >= 0);
    bool knowsDeathStab = (GameBootstrap_SkillIndexOf && GameBootstrap_SkillIndexOf(self, 43) >= 0);

    // Smart combat decision: Ride Uniria + Impale ONLY when Uniria+Impale beats walking Weapon Skill + Satan
    // (Uniria mobility advantage wins unless Weapon Skill + Satan deals substantially higher damage!).
    bool wantsUniria = uniriaAllowedMap && hasImpaleWeapon && knowsImpale && !knowsDeathStab &&
                       rolEvaluateDkImpalePreferred(self, login, cfg);

    // Scan main bag & Personal Shop for active Uniria (13:2) and Satan (13:1).
    int bagUniriaCount = 0, bagSatanCount = 0;
    int firstBagUniria = -1, lastBagUniria = -1;
    int firstBagSatan = -1, lastBagSatan = -1;
    for (uint32_t s = 12; s < bagEnd; ++s) {
        void *o = items[s];
        if ((uintptr_t)o < 0x100000000) continue;
        int16_t t = getItemTypeFromByteObj(o);
        if (t < 0 || ((const uint8_t *)o)[0x22] == 0) continue;
        bool bl = (s < 256 && s_dkPetBlacklistUntil[s] > now);
        if (t == 13 * 512 + 2) {
            bagUniriaCount++;
            if (!bl && firstBagUniria < 0) firstBagUniria = (int)s;
            lastBagUniria = (int)s;
        } else if (t == 13 * 512 + 1) {
            bagSatanCount++;
            if (!bl && firstBagSatan < 0) firstBagSatan = (int)s;
            lastBagSatan = (int)s;
        }
    }

    int firstPShopUniria = -1, firstPShopSatan = -1;
    if (pStart < pEnd) {
        for (uint32_t s = pStart; s < pEnd; ++s) {
            void *o = items[s];
            if ((uintptr_t)o < 0x100000000) continue;
            int16_t t = getItemTypeFromByteObj(o);
            if (t < 0 || ((const uint8_t *)o)[0x22] == 0) continue;
            bool bl = (s < 256 && s_dkPetBlacklistUntil[s] > now);
            if (bl) continue;
            if (t == 13 * 512 + 2 && firstPShopUniria < 0) firstPShopUniria = (int)s;
            else if (t == 13 * 512 + 1 && firstPShopSatan < 0) firstPShopSatan = (int)s;
        }
    }

    // 1. Equip / swap Slot 8 pet immediately.
    if (wantsUniria) {
        if (!ridingUniria) {
            int srcUniria = (firstBagUniria >= 0) ? firstBagUniria : firstPShopUniria;
            if (srcUniria >= 0) {
                if (hasSlot8Item) {
                    int dst = -1;
                    bool toPS = false;
                    if (slot8Type == 13 * 512 + 1 && pshopReady) {
                        dst = findDkEmptyPShop1x1Slot(login);
                        if (dst >= 0) toPS = true;
                    }
                    if (dst < 0) dst = findFirstEmptyBagSlotForQuiver(login);
                    if (dst >= 12) {
                        ROL_Log(@"[ROL DK Pet] Unequip Slot 8 (type=%d) -> slot %d (%s) to mount Uniria.",
                                slot8Type, dst, toPS ? "PShop" : "Bag");
                        moveItem(8, dst, toPS, false);
                    }
                    return;
                }
                ROL_Log(@"[ROL DK Pet] Equipping Horn of Uniria from slot %d -> Slot 8.", srcUniria);
                moveItem(srcUniria, 8, false, true);
                return;
            }
            // No Uniria anywhere: fallback to Satan if Slot 8 is empty.
            if (!hasSlot8Item) {
                int srcSatan = (firstBagSatan >= 0) ? firstBagSatan : firstPShopSatan;
                if (srcSatan >= 0) {
                    ROL_Log(@"[ROL DK Pet] Out of Uniria -> fallback Satan from slot %d -> Slot 8.", srcSatan);
                    moveItem(srcSatan, 8, false, true);
                    return;
                }
            }
        }
    } else {
        // Not ready for Impale (or on Death Stab / no-Uniria map): NEVER ride Uniria; use Satan instead.
        if (hasSlot8Item && !ridingSatan) {
            int dst = -1;
            bool toPS = false;
            if (slot8Type == 13 * 512 + 2 && bagUniriaCount >= 2 && pshopReady) {
                dst = findDkEmptyPShop1x1Slot(login);
                if (dst >= 0) toPS = true;
            }
            if (dst < 0) dst = findFirstEmptyBagSlotForQuiver(login);
            if (dst >= 12) {
                ROL_Log(@"[ROL DK Pet] Unequip Slot 8 (type=%d) -> slot %d (%s) (no Impale weapon/ready -> use Satan).",
                        slot8Type, dst, toPS ? "PShop" : "Bag");
                moveItem(8, dst, toPS, false);
            }
            return;
        }
        if (!ridingSatan && !hasSlot8Item) {
            int srcSatan = (firstBagSatan >= 0) ? firstBagSatan : firstPShopSatan;
            if (srcSatan >= 0) {
                ROL_Log(@"[ROL DK Pet] Equipping Satan from slot %d -> Slot 8.", srcSatan);
                moveItem(srcSatan, 8, false, true);
                return;
            }
        }
    }

    // 2. Bag <-> Personal Shop storage policy (keep max 2 in main bag, rest -> Personal Shop;
    //    when riding Uniria with an Impale weapon, move ALL Satans to Personal Shop).
    if (!pshopReady) return;

    int maxBagSatans = (ridingUniria && hasImpaleWeapon) ? 0 : 2;
    int maxBagUnirias = 2;

    if (bagSatanCount > maxBagSatans && lastBagSatan >= 12) {
        int dstPS = findDkEmptyPShop1x1Slot(login);
        if (dstPS >= 0) {
            ROL_Log(@"[ROL DK Pet] Moving Satan bag slot %d -> PShop slot %d (bagSatans=%d > max=%d).",
                    lastBagSatan, dstPS, bagSatanCount, maxBagSatans);
            moveItem(lastBagSatan, dstPS, true, false);
            return;
        }
    }
    if (bagUniriaCount > maxBagUnirias && lastBagUniria >= 12) {
        int dstPS = findDkEmptyPShop1x1Slot(login);
        if (dstPS >= 0) {
            ROL_Log(@"[ROL DK Pet] Moving Uniria bag slot %d -> PShop slot %d (bagUnirias=%d > max=%d).",
                    lastBagUniria, dstPS, bagUniriaCount, maxBagUnirias);
            moveItem(lastBagUniria, dstPS, true, false);
            return;
        }
    }

    // Pull spares back from Personal Shop to keep up to 2 ready in main bag for active pet type.
    if (wantsUniria && bagUniriaCount < 2 && firstPShopUniria >= 0) {
        int emptyBag = findFirstEmptyBagSlotForQuiver(login);
        if (emptyBag >= 12) {
            ROL_Log(@"[ROL DK Pet] Restocking Uniria PShop slot %d -> bag slot %d.", firstPShopUniria, emptyBag);
            moveItem(firstPShopUniria, emptyBag, false, false);
            return;
        }
    }
    if (!wantsUniria && bagSatanCount < 2 && firstPShopSatan >= 0) {
        int emptyBag = findFirstEmptyBagSlotForQuiver(login);
        if (emptyBag >= 12) {
            ROL_Log(@"[ROL DK Pet] Restocking Satan PShop slot %d -> bag slot %d.", firstPShopSatan, emptyBag);
            moveItem(firstPShopSatan, emptyBag, false, false);
            return;
        }
    }
}

static bool isDkImpaleReady(void *self, const DkInventory &inventory, const DkGear &main) {
    if (!self || !GameBootstrap_SkillIndexOf) return false;
    if (GameBootstrap_SkillIndexOf(self, 47) < 0) return false; // Must have learned Impale
    if (!main.mainWeapon() || !main.spear()) return false;      // Impale requires a Spear (Serpent Spear / Great Scythe / Bill of Balrog)
    if (!isDkUniriaAllowed(self)) return false;
    void *pet = inventory.items ? inventory.items[8] : nullptr;
    bool mountedUniria = (uintptr_t)pet >= 0x100000000 &&
                         getItemTypeFromByteObj(pet) == 13 * 512 + 2 &&
                         ((const uint8_t *)pet)[0x22] > 0;
    if (!mountedUniria) return false;
    void *login = getLoginClient(self);
    if ((uintptr_t)login >= 0x100000000 && g_offset_login_curMp > 0 && g_offset_login_maxMp > 0) {
        int curMp = *(int32_t *)((uintptr_t)login + g_offset_login_curMp);
        int maxMp = *(int32_t *)((uintptr_t)login + g_offset_login_maxMp);
        if (maxMp >= 8 && curMp < 8) return false;
    }
    return getHeroMpPercent() > 0.0f;
}

static int dkHelperBuildSkill(void *self, ROLSettings *cfg) {
    auto knows = [self](int skill) { return skill > 0 && GameBootstrap_SkillIndexOf(self, skill) >= 0; };
    // Goal: once Death Stab (43) is learned, switch to Death Stab immediately.
    if (knows(43)) return 43;
    DkInventory inventory(getLoginClient(self), cfg);
    if (!inventory.items) return 0;
    DkGear main = readDkGearPacket(inventory.items[0]);
    // First priority combo: Uniria + Impale + Spear when smart combat evaluator prefers Uniria+Impale over walking Weapon+Satan.
    if (isDkImpaleReady(self, inventory, main) && rolEvaluateDkImpalePreferred(self, getLoginClient(self), cfg)) return 47;
    // Fallback when Impale cannot be used (early stage, no Uniria, no-Uniria map, or non-spear like Crystal Morning Star / Crystal Sword before Death Stab): use equipped weapon Skill.
    if (!main.mainWeapon()) {
        DkGear offhand = readDkGearPacket(inventory.items[1]);
        if (offhand.mainWeapon() || (offhand.kriss() && offhand.skill)) main = offhand;
    }
    if (!main.mainWeapon() && !(main.kriss() && main.skill)) return 0;
    if (knows(main.skillId)) return main.skillId;
    for (int skill : {22, 23, 21, 20, 19, 56}) {
        if (knows(skill)) return skill;
    }
    return 0;
}

static int findDkEmptyBagSlotForItem(void *login, const DkGear &item) {
    bool needs2x4 = item.twoHands || item.height >= 4 || item.width >= 2;
    if (item.kriss()) {
        int slot = findFirstEmptyBagSlotForGear(login, 0);
        return slot;
    }
    if (item.category() >= 7 && item.category() <= 11) {
        return findFirstEmptyBagSlotForGear(login, 0);
    }
    if (needs2x4) {
        int slot = findFirstEmpty2x4BagSlot(login, 0);
        if (slot < 12 && !item.twoHands) slot = findFirstEmptyBagSlotForGear(login, 0);
        return slot;
    }
    return findFirstEmptyBagSlotForGear(login, 0);
}

static bool equipDkBuildGear(void *login, ROLSettings *cfg, NSTimeInterval now, bool unsafeSwap) {
    DkInventory inventory(login, cfg);
    if (!inventory.items) return false;
    struct DisplacedGear {
        int slot = -1, bag = -1, type = -1;
    };
    struct Swap {
        int source = -1, target = -1, type = -1;
        bool clearOffhand = false, equipping = false, restoring = false;
        DisplacedGear oldMain, oldOffhand;
    };
    static Swap swap;
    static NSTimeInterval nextMove = 0, retryAt = 0;
    static int rejectedSource = -1, rejectedType = -1;
    static NSString *movingHero = nil;
    if (![movingHero isEqualToString:cfg.characterName ?: @""]) {
        movingHero = [cfg.characterName ?: @"" copy];
        nextMove = 0;
        rejectedSource = -1;
        swap = {};
    }
    if (now < nextMove) return swap.source >= 0;
    auto at = [&](int slot) { return readDkGearPacket(inventory.items[slot]); };
    auto move = [&](int source, int destination) {
        nextMove = now + 1.4;
        emitCorrelatedHumanInput(2, 0.0f, 0.0f);
        MuLoginClient_SendItemMove(login, source, destination);
        invalidateOwnedSkillScan();
        return true;
    };

    if (swap.source >= 0) {
        if (swap.equipping && at(swap.target).type == swap.type) {
            ROL_Log(@"[ROL DK Farmer] Equipped item type=%d into slot %d.", swap.type, swap.target);
            swap = {};
            return false;
        }
        DkGear candidate = at(swap.source);
        auto wasCleared = [&](const DisplacedGear &old) {
            return old.bag < 0 || (at(old.slot).type < 0 && at(old.bag).type == old.type);
        };
        if (swap.equipping || !inventory.canEquip(candidate) || candidate.type != swap.type ||
            !wasCleared(swap.oldMain) || !wasCleared(swap.oldOffhand)) swap.restoring = true;

        if (!swap.restoring) {
            int slot = swap.clearOffhand && at(1).type >= 0 ? 1 : swap.target;
            DkGear old = at(slot);
            if (old.type < 0) {
                swap.equipping = true;
                return move(swap.source, swap.target);
            }
            int empty = findDkEmptyBagSlotForItem(login, old);
            if (empty >= 12) {
                DisplacedGear &displaced = slot == swap.target ? swap.oldMain : swap.oldOffhand;
                displaced = {slot, empty, old.type};
                return move(slot, empty);
            }
            swap.restoring = true;
        }

        for (auto *old : {&swap.oldMain, &swap.oldOffhand}) {
            if (old->bag >= 12 && at(old->slot).type < 0 && at(old->bag).type == old->type) {
                int source = old->bag;
                old->bag = -1;
                return move(source, old->slot);
            }
        }
        rejectedSource = swap.source;
        rejectedType = swap.type;
        retryAt = now + 30;
        swap = {};
        return false;
    }
    if (unsafeSwap) return false;

    auto startSwap = [&](int source, int target, const DkGear &candidate, bool offhandMustBeEmpty) {
        swap = {source, target, candidate.type, offhandMustBeEmpty};
        return true;
    };
    DkGear main = at(0), offhand = at(1);
    DkGear bestWeapon = main, bestArmor[5] = {};
    int weaponSlot = -1, krissSlot = -1, offSwordSlot = -1, armorSlot[5] = {-1, -1, -1, -1, -1};
    DkGear bestKriss = offhand.kriss() ? offhand : DkGear{};
    DkGear bestOffSword = offhand.oneHandSword() ? offhand : offhand;
    for (int slot = 2; slot <= 6; ++slot) bestArmor[slot - 2] = at(slot);
    bool prefer2H = rolIsHeroTwoHandedPath(cfg);
    for (uint32_t slot = 1; slot < inventory.count; ++slot) {
        if (slot > 1 && slot < 12) continue;
        DkGear item = at(slot);
        if ((int)slot == rejectedSource && item.type == rejectedType && now < retryAt) continue;
        if (!inventory.canEquip(item)) continue;
        if (isBetterDkWeapon(item, bestWeapon, prefer2H)) {
            bestWeapon = item;
            weaponSlot = (int)slot;
        }
        if (slot < 12) continue;
        // Ưu tiên gắn kiếm 1 tay tốt nhất (Blade 0:5, kiếm Exc/kiếm rơi xịn) vào tay phụ (slot 1) khi cầm vũ khí 1 tay!
        if (!main.twoHands && item.oneHandSword() && (int)slot != weaponSlot) {
            if (isBetterDkOffhandSword(item, bestOffSword, inventory.level)) {
                bestOffSword = item;
                offSwordSlot = (int)slot;
            }
        }
        // Kriss CHỈ dùng tới Lv < 20 (sang Devias Lv 20+ dùng 2 kiếm 1 tay như đôi Blade, không gắn lại Kriss!)
        if (inventory.level < 20 && !offhand.oneHandSword() && item.kriss() && (!offhand.excellent || item.excellent)) {
            bool betterKriss = !bestKriss.kriss() ||
                               (item.excellent && !bestKriss.excellent) ||
                               (item.excellent == bestKriss.excellent && item.quality > bestKriss.quality);
            if (betterKriss) {
                bestKriss = item;
                krissSlot = (int)slot;
            }
        }
        int armor = item.category() - 7;
        if (armor >= 0 && armor < 5 && isBetterDkArmor(item, bestArmor[armor])) {
            bestArmor[armor] = item;
            armorSlot[armor] = (int)slot;
        }
    }
    if (weaponSlot >= 0) {
        return startSwap(weaponSlot, 0, bestWeapon, bestWeapon.twoHands && weaponSlot != 1);
    }
    if (!main.twoHands && offSwordSlot >= 0) {
        return startSwap(offSwordSlot, 1, bestOffSword, false);
    }
    if (!main.twoHands && inventory.level < 20 && krissSlot >= 0) {
        return startSwap(krissSlot, 1, bestKriss, false);
    }
    for (int armor = 0; armor < 5; ++armor) {
        if (armorSlot[armor] >= 0) return startSwap(armorSlot[armor], armor + 2, bestArmor[armor], false);
    }
    // Unequip disallowed 1H axe/mace in offhand (never leave main hand bare-handed if no other weapon is equipped).
    if (offhand.type >= 0 && offhand.category() >= 1 && offhand.category() <= 3 && !offhand.twoHands &&
        !(1 == rejectedSource && now < retryAt)) {
        int empty = findDkEmptyBagSlotForItem(login, offhand);
        if (empty >= 12) {
            rejectedSource = 1;
            rejectedType = offhand.type;
            retryAt = now + 30;
            return move(1, empty);
        }
    }
    return false;
}

static constexpr int kDkGearNpcs[] = {251, 230, 248}; // Hanzo (114,141), Alex (63,131), Herald (183,137)
static constexpr int kDkOfferCount = 8;               // 0=Kriss, 1=Serpent Spear, 2=Starter main weapon, 3..7=Scale 5 parts
static constexpr int kDkMaxShopOffers = 64;

struct DkShopOffer {
    DkGear gear;
    int slot = -1;
    int group = -1;
};

struct DkShopCatalog {
    DkShopOffer offers[kDkMaxShopOffers];
    int count = 0;
    NSTimeInterval lastScan = 0;
    int lastFailGold = -1;
    int lastFailStr = -1;
    int lastFailAgi = -1;
    bool scannedOnce = false;
};

static DkShopCatalog s_dkShops[3];
static NSString *s_dkShopHero = nil;
static bool s_dkBuildShopCatalogLoaded = false;
static NSString *s_dkEquippedScanDoneHero = nil;

static inline int dkShopIndexForNpc(int npc) {
    if (npc == 251) return 0; // Hanzo
    if (npc == 230) return 1; // Alex
    return 2;                 // Herald
}

static NSString *dkShopCacheFilePath(void) {
    return [getContainerDocumentsPath() stringByAppendingPathComponent:@"rol_dk_shop_cache.json"];
}

static NSString *dkEquippedBaselineFilePath(ROLSettings *cfg) {
    NSString *hero = (cfg && cfg.characterName.length > 0) ? cfg.characterName : @"default";
    NSMutableString *safe = [NSMutableString string];
    for (NSUInteger i = 0; i < hero.length; i++) {
        unichar ch = [hero characterAtIndex:i];
        if ((ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') || (ch >= '0' && ch <= '9') || ch == '_' || ch == '-') {
            [safe appendFormat:@"%C", ch];
        }
    }
    if (safe.length == 0) [safe appendString:@"default"];
    return [getContainerDocumentsPath() stringByAppendingPathComponent:
            [NSString stringWithFormat:@"rol_dk_equipped_%@.json", safe]];
}

static void saveDkShopCatalogCache(void) {
    NSMutableArray *shopsArr = [NSMutableArray arrayWithCapacity:3];
    for (int s = 0; s < 3; ++s) {
        const DkShopCatalog &cat = s_dkShops[s];
        NSMutableArray *offersArr = [NSMutableArray arrayWithCapacity:cat.count];
        for (int i = 0; i < cat.count; ++i) {
            const DkShopOffer &o = cat.offers[i];
            [offersArr addObject:@{
                @"slot": @(o.slot),
                @"group": @(o.group),
                @"type": @(o.gear.type),
                @"str": @(o.gear.str),
                @"agi": @(o.gear.agi),
                @"vit": @(o.gear.vit),
                @"ene": @(o.gear.ene),
                @"level": @(o.gear.level),
                @"itemLevel": @(o.gear.itemLevel),
                @"defense": @(o.gear.defense),
                @"damage": @(o.gear.damage),
                @"quality": @(o.gear.quality),
                @"skillId": @(o.gear.skillId),
                @"price": @(o.gear.price),
                @"width": @(o.gear.width),
                @"height": @(o.gear.height),
                @"skill": @(o.gear.skill),
                @"luck": @(o.gear.luck),
                @"excellent": @(o.gear.excellent),
                @"twoHands": @(o.gear.twoHands),
                @"eligible": @(o.gear.eligible),
                @"option": @(o.gear.option),
                @"tier": @((int)o.gear.tier)
            }];
        }
        [shopsArr addObject:@{
            @"scannedOnce": @(cat.scannedOnce),
            @"lastFailGold": @(cat.lastFailGold),
            @"lastFailStr": @(cat.lastFailStr),
            @"lastFailAgi": @(cat.lastFailAgi),
            @"offers": offersArr
        }];
    }
    NSData *data = [NSJSONSerialization dataWithJSONObject:@{ @"shops": shopsArr } options:0 error:nil];
    if (data) {
        [data writeToFile:dkShopCacheFilePath() atomically:YES];
    }
}

static void loadDkShopCatalogCache(void) {
    s_dkBuildShopCatalogLoaded = true;
    NSData *data = [NSData dataWithContentsOfFile:dkShopCacheFilePath()];
    if (!data) return;
    NSDictionary *root = [NSJSONSerialization JSONObjectWithData:data options:0 error:nil];
    if (![root isKindOfClass:[NSDictionary class]]) return;
    NSArray *shopsArr = root[@"shops"];
    if (![shopsArr isKindOfClass:[NSArray class]] || shopsArr.count < 3) return;
    for (int s = 0; s < 3; ++s) {
        NSDictionary *sd = shopsArr[s];
        if (![sd isKindOfClass:[NSDictionary class]]) continue;
        DkShopCatalog &cat = s_dkShops[s];
        cat = {};
        cat.scannedOnce = [sd[@"scannedOnce"] boolValue];
        cat.lastFailGold = sd[@"lastFailGold"] ? [sd[@"lastFailGold"] intValue] : -1;
        cat.lastFailStr = sd[@"lastFailStr"] ? [sd[@"lastFailStr"] intValue] : -1;
        cat.lastFailAgi = sd[@"lastFailAgi"] ? [sd[@"lastFailAgi"] intValue] : -1;
        NSArray *offersArr = sd[@"offers"];
        if ([offersArr isKindOfClass:[NSArray class]]) {
            for (NSDictionary *od in offersArr) {
                if (cat.count >= kDkMaxShopOffers || ![od isKindOfClass:[NSDictionary class]]) break;
                DkShopOffer o;
                o.slot = [od[@"slot"] intValue];
                o.group = [od[@"group"] intValue];
                o.gear.type = [od[@"type"] intValue];
                o.gear.str = [od[@"str"] intValue];
                o.gear.agi = [od[@"agi"] intValue];
                o.gear.vit = [od[@"vit"] intValue];
                o.gear.ene = [od[@"ene"] intValue];
                o.gear.level = [od[@"level"] intValue];
                o.gear.itemLevel = [od[@"itemLevel"] intValue];
                o.gear.defense = [od[@"defense"] intValue];
                o.gear.damage = [od[@"damage"] intValue];
                o.gear.quality = [od[@"quality"] intValue];
                o.gear.skillId = [od[@"skillId"] intValue];
                o.gear.price = [od[@"price"] intValue];
                o.gear.width = [od[@"width"] intValue];
                o.gear.height = [od[@"height"] intValue];
                o.gear.skill = [od[@"skill"] boolValue];
                o.gear.luck = [od[@"luck"] boolValue];
                o.gear.excellent = [od[@"excellent"] boolValue];
                o.gear.twoHands = [od[@"twoHands"] boolValue];
                o.gear.eligible = [od[@"eligible"] boolValue];
                o.gear.option = [od[@"option"] intValue];
                o.gear.tier = (DkWeaponTier)[od[@"tier"] intValue];
                cat.offers[cat.count++] = o;
            }
        }
    }
    ROL_Log(@"[ROL DK Farmer] Loaded persisted shop cache: Hanzo=%d(%d), Alex=%d(%d), Herald=%d(%d).",
            s_dkShops[0].scannedOnce, s_dkShops[0].count,
            s_dkShops[1].scannedOnce, s_dkShops[1].count,
            s_dkShops[2].scannedOnce, s_dkShops[2].count);
}

static void syncDkShopBuildHero(ROLSettings *cfg) {
    NSString *hero = cfg.characterName ?: @"";
    if (!s_dkBuildShopCatalogLoaded) {
        loadDkShopCatalogCache();
    }
    if ([s_dkShopHero isEqualToString:hero]) return;
    s_dkShopHero = [hero copy];
    // Chỉ reset fail snapshot theo nhân vật; GIỮ NGUYÊN catalog shop đã quét lưu trên đĩa!
    for (auto &shop : s_dkShops) {
        shop.lastScan = 0;
    }
}

struct DkOwnedGearSummary {
    DkGear equipped[7];
    DkGear bestWeapon;       // Best mainWeapon across slot 0 and bag (that canPlan)
    DkGear bestArmor[5];     // Best armor per part (0..4) across equipped and bag (that canPlan)
    bool hasKriss = false;
    bool hasScale[5] = {};
    bool armorSatisfied[5] = {}; // Scale Luck+Opt, Excellent, +6 trở lên, hoặc set cao hơn Scale (Brass/Plate/Dragon...)
    bool hasSerpentOrHigher = false;
    bool hasHighMainWeapon = false; // Vũ khí chính đang mặc là Exc hoặc +6 trở lên
    bool hasAnyWeapon = false;

    static inline bool armorExceedsOrMatchesScale(const DkGear &g) {
        if (g.type < 0) return false;
        if (g.scale() || g.excellent || g.itemLevel >= 6) return true;
        if (g.subtype() == 6 && (g.luck || g.option > 0 || g.itemLevel >= 3)) return true;
        int tier = getDkShopArmorTier(g.subtype());
        return (tier > 3); // Brass(4), Plate(5), Dragon(7), Black Dragon(9), Phoenix(11), Great Dragon(13)...
    }

    int heroLevel = 1;
    int countBladeOrBetter1H = 0;
    DkGear bestOffhand1H;

    explicit DkOwnedGearSummary(const DkInventory &inventory) {
        heroLevel = inventory.level > 0 ? inventory.level : 1;
        if (!inventory.items) return;
        for (int i = 0; i < 7; ++i) equipped[i] = readDkGearPacket(inventory.items[i]);
        if (equipped[0].category() >= 0 && equipped[0].category() <= 3) hasAnyWeapon = true;
        if (equipped[0].mainWeapon()) bestWeapon = equipped[0];
        if (equipped[1].oneHandSword()) bestOffhand1H = equipped[1];
        if (equipped[0].type >= 0 && (equipped[0].excellent || equipped[0].itemLevel >= 6)) {
            hasHighMainWeapon = true;
        }
        for (int part = 0; part < 5; ++part) {
            bestArmor[part] = equipped[2 + part];
            if (equipped[2 + part].scale()) hasScale[part] = true;
            if (armorExceedsOrMatchesScale(equipped[2 + part])) armorSatisfied[part] = true;
        }
        for (uint32_t slot = 0; slot < inventory.count; ++slot) {
            if (slot >= 7 && slot < 12) continue;
            DkGear item = slot < 7 ? equipped[slot] : readDkGearPacket(inventory.items[slot]);
            if (item.type < 0) continue;
            if (item.kriss()) hasKriss = true;
            if (item.category() >= 0 && item.category() <= 3) hasAnyWeapon = true;
            if (!inventory.canPlan(item)) continue;
            if (item.isBladeOrStronger1H()) countBladeOrBetter1H++;
            if (item.oneHandSword() && isBetterDkOffhandSword(item, bestOffhand1H, heroLevel)) {
                bestOffhand1H = item;
            }
            if (item.mainWeapon()) {
                if (item.tier >= DkWeaponTier::SerpentSpear) hasSerpentOrHigher = true;
                if (isBetterDkWeapon(item, bestWeapon)) bestWeapon = item;
            }
            int part = item.category() - 7;
            if (part >= 0 && part < 5) {
                if (item.scale()) hasScale[part] = true;
                if (armorExceedsOrMatchesScale(item)) armorSatisfied[part] = true;
                if (isBetterDkArmor(item, bestArmor[part])) bestArmor[part] = item;
            }
        }
    }

    bool prefer2H = false;
    bool wantsGroup(int group) const {
        if (group == 0) {
            if (prefer2H || hasSerpentOrHigher || (bestWeapon.mainWeapon() && bestWeapon.twoHands)) return false;
            if (heroLevel < 20) {
                // Lv < 20 nhánh 1H: mua 1 cây Kriss cầm tay phụ
                return !hasKriss && !hasHighMainWeapon;
            }
            // Lv >= 20 (Devias) nhánh 1H: bỏ Kriss, mua thanh Blade (0:5) thứ 2 cầm tay phụ nếu chưa đủ đôi Blade / kiếm 1 tay mạnh hơn!
            return !equipped[1].isBladeOrStronger1H() && countBladeOrBetter1H < 2;
        }
        if (group == 1) {
            // Serpent Spear 2H tại Alex CHỈ dành cho nhánh vũ khí 2 tay (nhánh 1 tay dùng đôi Blade -> kiếm 1 tay rơi ngon hơn!)
            return prefer2H && !hasSerpentOrHigher && !hasHighMainWeapon;
        }
        if (group == 2) {
            if (hasSerpentOrHigher || hasHighMainWeapon) return false;
            if (!prefer2H && heroLevel >= 20) {
                // Lv >= 20 nhánh 1H: nâng cấp tay chính lên Blade (max kiếm 1 tay trong shop Hanzo) nếu chưa cầm Blade trở lên!
                return !bestWeapon.isBladeOrStronger1H();
            }
            // Lv < 20 (hoặc nhánh 2H): chỉ mua 1 lần Vũ khí khởi đầu (+Skill) tốt nhất hiện dùng được
            return !bestWeapon.mainWeapon();
        }
        if (group >= 3 && group < kDkOfferCount) {
            int part = group - 3;
            return !armorSatisfied[part];
        }
        return false;
    }

    bool wantsOffer(int group, const DkGear &item) const {
        if (!wantsGroup(group)) return false;
        if (group == 0) {
            if (heroLevel < 20) return item.kriss();
            return item.oneHandSword() && item.skill && (item.blade() || isBetterDkOffhandSword(item, equipped[1], heroLevel));
        }
        if (group == 1) return item.mainWeapon() && item.tier == DkWeaponTier::SerpentSpear;
        if (group == 2) {
            if (!prefer2H && heroLevel >= 20) {
                return item.oneHandSword() && item.skill && (item.blade() || isBetterDkWeapon(item, bestWeapon, false));
            }
            return isBetterDkWeapon(item, bestWeapon, prefer2H);
        }
        if (group >= 3 && group < kDkOfferCount) {
            int part = group - 3;
            return item.scale() && item.category() == 7 + part && isBetterDkArmor(item, bestArmor[part]);
        }
        return false;
    }
};

// Quét toàn bộ trang bị đang mặc ngay khi đăng nhập vào game, đối chiếu với config build và lưu snapshot xuống đĩa
// để lần đăng nhập sau không phải chạy lại các shop kiểm tra đồ một cách vô ích!
static void scanAndSaveDkEquippedOnLogin(void *login, ROLSettings *cfg) {
    if ((uintptr_t)login < 0x100000000 || !cfg) return;
    NSString *hero = cfg.characterName ?: @"default";
    if ([s_dkEquippedScanDoneHero isEqualToString:hero]) return;
    DkInventory inventory(login, cfg);
    if (!inventory.items || inventory.count < 12) return;

    // Đảm bảo ít nhất dữ liệu slot trang bị đã sẵn sàng (heroLevel > 0 hoặc đã có món đồ/stats > 0)
    if (inventory.str <= 0 && inventory.agi <= 0 && cfg.heroLevel <= 0) return;
    syncDkShopBuildHero(cfg);
    DkOwnedGearSummary owned(inventory);
    owned.prefer2H = rolIsHeroTwoHandedPath(cfg);

    s_dkEquippedScanDoneHero = [hero copy];
    NSMutableArray *eqTypes = [NSMutableArray arrayWithCapacity:7];
    NSMutableArray *eqLvls = [NSMutableArray arrayWithCapacity:7];
    int armorSatCount = 0;
    for (int i = 0; i < 7; ++i) {
        [eqTypes addObject:@(owned.equipped[i].type)];
        [eqLvls addObject:@(owned.equipped[i].itemLevel)];
    }
    NSMutableArray *armSat = [NSMutableArray arrayWithCapacity:5];
    for (int p = 0; p < 5; ++p) {
        if (owned.armorSatisfied[p]) armorSatCount++;
        [armSat addObject:@(owned.armorSatisfied[p])];
    }

    // Nếu trên người đã mặc đủ vũ khí + giáp vượt/bằng đồ shop -> đánh dấu các shop đã được đối chiếu xong
    // để tuyệt đối không chạy về shop quét lại khi mới đăng nhập!
    bool shopsUpdated = false;
    if (!owned.wantsGroup(0) && !owned.wantsGroup(2) && armorSatCount >= 5 && !s_dkShops[0].scannedOnce) {
        s_dkShops[0].scannedOnce = true; shopsUpdated = true;
    }
    if (!owned.wantsGroup(1) && armorSatCount >= 5 && !s_dkShops[1].scannedOnce) {
        s_dkShops[1].scannedOnce = true; shopsUpdated = true;
    }
    if (armorSatCount >= 5 && !s_dkShops[2].scannedOnce) {
        s_dkShops[2].scannedOnce = true; shopsUpdated = true;
    }
    if (shopsUpdated) {
        saveDkShopCatalogCache();
    }

    NSDictionary *snap = @{
        @"hero": hero,
        @"level": @(cfg.heroLevel),
        @"equipped_types": eqTypes,
        @"equipped_levels": eqLvls,
        @"has_weapon": @(owned.hasAnyWeapon),
        @"has_serpent_or_higher": @(owned.hasSerpentOrHigher),
        @"has_high_weapon": @(owned.hasHighMainWeapon),
        @"has_kriss": @(owned.hasKriss),
        @"armor_satisfied": armSat,
        @"armor_satisfied_count": @(armorSatCount),
        @"updated": @((long)[[NSDate date] timeIntervalSince1970])
    };
    NSData *data = [NSJSONSerialization dataWithJSONObject:snap options:0 error:nil];
    if (data) {
        [data writeToFile:dkEquippedBaselineFilePath(cfg) atomically:YES];
    }
    ROL_Log(@"[ROL GearScan] ✅ Mới vào game đã quét trang bị đang mặc '%@' (Lv%ld): Vũ khí=%d (Serpent+=%d, High+6/Exc=%d), Kriss=%d, Giáp đạt chuẩn=%d/5 -> Đã lưu đối chiếu!",
            hero, (long)cfg.heroLevel, owned.equipped[0].type, (int)owned.hasSerpentOrHigher,
            (int)owned.hasHighMainWeapon, (int)owned.hasKriss, armorSatCount);
}

static bool selectBestShopPlans(const DkInventory &inventory, const DkOwnedGearSummary &owned,
                                const DkShopCatalog &catalog, int gold, int (&shopSlots)[kDkOfferCount]) {
    for (int &slot : shopSlots) slot = -1;
    DkGear chosen[kDkOfferCount];
    bool any = false;

    for (int i = 0; i < catalog.count; ++i) {
        const DkShopOffer &offer = catalog.offers[i];
        int group = offer.group;
        if (group < 0 || group >= kDkOfferCount || offer.slot < 0) continue;
        if (!inventory.canPlan(offer.gear) || !owned.wantsOffer(group, offer.gear)) continue;
        if (offer.gear.price > 0 && gold >= 0 && gold < offer.gear.price) continue;

        bool equippableNow = inventory.canEquip(offer.gear);
        // For starter swords / Lv20+ dual Blade (group 2, and group 0 when Lv>=20): only buy when currently equippable!
        // For Kriss (0 at Lv<20), Serpent Spear (1), and Scale armor (3..7): buy when equippable or close (missing <= 15).
        if ((group == 2 || (group == 0 && owned.heroLevel >= 20)) && !equippableNow) continue;
        if (group != 2 && !(group == 0 && owned.heroLevel >= 20) && !equippableNow && inventory.missing(offer.gear) > 15) continue;

        if (shopSlots[group] < 0) {
            shopSlots[group] = offer.slot;
            chosen[group] = offer.gear;
            any = true;
            continue;
        }
        if (group == 2 || (group == 0 && owned.heroLevel >= 20)) {
            if (isBetterDkWeapon(offer.gear, chosen[group], owned.prefer2H)) {
                shopSlots[group] = offer.slot;
                chosen[group] = offer.gear;
            }
        } else {
            int curMissing = inventory.missing(chosen[group]);
            int candMissing = inventory.missing(offer.gear);
            if (candMissing < curMissing || (candMissing == curMissing && offer.gear.quality > chosen[group].quality)) {
                shopSlots[group] = offer.slot;
                chosen[group] = offer.gear;
            }
        }
    }
    return any;
}

static int pickDkBuildShop(void *login, ROLSettings *cfg, int map, int gold, NSTimeInterval now) {
    // Lv 1 chưa có tiền: đi đánh quái nhỏ tích Zen trước, KHÔNG chạy về shop khi mới có vài trăm Zen!
    if (gold < (map == 0 ? 5000 : 18000)) return -1;
    DkInventory inventory(login, cfg);
    if (!inventory.items) return -1;
    syncDkShopBuildHero(cfg);
    DkOwnedGearSummary owned(inventory);
    owned.prefer2H = rolIsHeroTwoHandedPath(cfg);

    // Đếm số món giáp Scale còn thiếu để gom mua theo đợt (tránh chạy về Herald mua lẻ 1 món!)
    int missingArmorCount = 0;
    for (int p = 0; p < 5; ++p) {
        if (!owned.armorSatisfied[p]) missingArmorCount++;
    }

    // Visit order: Hanzo (251, inside safezone) -> Herald (248, East Gate Scale) -> Alex (230, West Gate 63,131 Serpent Spear).
    static constexpr int kVisitOrder[3] = {0, 2, 1};
    for (int ord = 0; ord < 3; ++ord) {
        int shopIdx = kVisitOrder[ord];
        const DkShopCatalog &catalog = s_dkShops[shopIdx];

        bool shopRelevant = false;
        if (shopIdx == 0) {
            shopRelevant = owned.wantsGroup(0) || owned.wantsGroup(2) || (missingArmorCount > 0);
        } else if (shopIdx == 1) {
            shopRelevant = owned.wantsGroup(1) || (missingArmorCount > 0);
            if (!owned.hasAnyWeapon && inventory.level < 10) shopRelevant = false;
        } else {
            shopRelevant = (missingArmorCount > 0);
        }
        if (!shopRelevant) continue;

        // Ngưỡng Zen theo từng mốc xa nhau để cày cấp & gom Zen trước, về mua 1 lần nhiều món:
        // - Mốc 1 (Hanzo - Vũ khí khởi đầu + Kriss): tích đủ >= 8,000 Zen (hoặc >= 5,000 nếu Lv >= 6)
        // - Mốc 1B (Hanzo Lv 20+ nhánh 1H - Đôi Blade): tích đủ >= 25,000 Zen (Lorencia) / >= 40,000 Zen (từ Devias) để mua trọn đôi 1 lượt!
        // - Mốc 2 (Herald - Gom giáp Scale theo đợt): tích đủ >= 35,000 Zen (tại Lorencia) / >= 45,000 Zen (từ map khác)
        // - Mốc 3 (Alex nhánh 2H - Nhảy thẳng lên Serpent Spear): tích đủ >= 45,000 Zen (tại Lorencia) / >= 60,000 Zen (từ map khác)
        int minGoldForShop = 8000;
        if (shopIdx == 0) {
            if (!owned.prefer2H && inventory.level >= 20 && (owned.wantsGroup(0) || owned.wantsGroup(2))) {
                minGoldForShop = (map == 0 ? 25000 : 40000);
            } else {
                minGoldForShop = (owned.wantsGroup(2) || owned.wantsGroup(0))
                    ? ((inventory.level >= 6) ? 5000 : 8000)
                    : (map == 0 ? 35000 : 45000);
            }
        } else if (shopIdx == 2) {
            minGoldForShop = (map == 0 ? 35000 : 45000);
        } else if (shopIdx == 1) {
            minGoldForShop = (map == 0 ? 45000 : 60000);
        }
        if (gold < minGoldForShop) continue;

        if (!catalog.scannedOnce) {
            if (map != 0 && owned.hasAnyWeapon && inventory.level > 25) continue;
            if (catalog.lastScan > 0 && now - catalog.lastScan < 180.0) continue;
            return kDkGearNpcs[shopIdx];
        }

        int planned[kDkOfferCount];
        if (!selectBestShopPlans(inventory, owned, catalog, gold, planned)) {
            continue;
        }

        // Nếu chỉ mua giáp lẻ (không có vũ khí/Kriss trong giỏ): chờ mua được >= 2 món 1 lượt (hoặc món cuối cùng còn thiếu)!
        bool hasWeaponInPlan = (planned[0] >= 0 || planned[1] >= 0 || planned[2] >= 0);
        if (!hasWeaponInPlan) {
            int armorPlannedCnt = 0;
            for (int g = 3; g < kDkOfferCount; ++g) if (planned[g] >= 0) armorPlannedCnt++;
            if (armorPlannedCnt < 2 && missingArmorCount > 1 && gold < 65000) {
                continue;
            }
        }

        if (catalog.lastFailGold >= 0 && gold <= catalog.lastFailGold &&
            inventory.str <= catalog.lastFailStr && inventory.agi <= catalog.lastFailAgi) {
            continue;
        }

        NSTimeInterval cooldown = (map == 0 ? 240.0 : 420.0);
        if (catalog.lastScan > 0 && now - catalog.lastScan < cooldown) continue;
        return kDkGearNpcs[shopIdx];
    }
    return -1;
}

static void readDkBuildShop(void *login, ROLSettings *cfg, int npc, void **items, uint32_t count,
                            int (&shopSlots)[kDkOfferCount]) {
    for (int &slot : shopSlots) slot = -1;
    syncDkShopBuildHero(cfg);
    int shopIdx = dkShopIndexForNpc(npc);
    DkShopCatalog &catalog = s_dkShops[shopIdx];
    catalog.count = 0;
    catalog.scannedOnce = true;

    DkInventory inventory(login, cfg);
    if (!inventory.items) return;
    int gold = (MuLoginClient_get_Gold ? MuLoginClient_get_Gold(login) : -1);

    for (uint32_t slot = 0; slot < count && catalog.count < kDkMaxShopOffers; ++slot) {
        DkGear item = readDkGear(items[slot]);
        if (!inventory.canPlan(item)) continue;
        if (npc == 251 && item.kriss()) {
            catalog.offers[catalog.count++] = { item, (int)slot, 0 };
        } else if (npc == 230 && item.mainWeapon() && item.tier == DkWeaponTier::SerpentSpear) {
            catalog.offers[catalog.count++] = { item, (int)slot, 1 };
        } else if (npc == 251 && item.mainWeapon()) {
            catalog.offers[catalog.count++] = { item, (int)slot, 2 };
            // Kiếm 1 tay có Skill (đặc biệt Blade 0:5) tại Hanzo -> đăng ký thêm cho tay phụ (group 0) để Lv 20+ mua được cả đôi 2 thanh Blade!
            if (item.oneHandSword() && catalog.count < kDkMaxShopOffers) {
                catalog.offers[catalog.count++] = { item, (int)slot, 0 };
            }
        } else if (item.scale()) {
            int group = 3 + (item.category() - 7);
            catalog.offers[catalog.count++] = { item, (int)slot, group };
        }
    }

    DkOwnedGearSummary owned(inventory);
    owned.prefer2H = rolIsHeroTwoHandedPath(cfg);
    selectBestShopPlans(inventory, owned, catalog, gold, shopSlots);
    saveDkShopCatalogCache();
    ROL_Log(@"[ROL DK Farmer] Scanned NPC %d: %d relevant offers cached & persisted (gold=%d, STR=%d, AGI=%d).",
            npc, catalog.count, gold, inventory.str, inventory.agi);
}

static void markDkBuildShopVisit(ROLSettings *cfg, int npc, NSTimeInterval now) {
    syncDkShopBuildHero(cfg);
    s_dkShops[dkShopIndexForNpc(npc)].lastScan = now;
}

static void markDkBuildShopBuyFailed(void *login, ROLSettings *cfg, int npc, int gold) {
    syncDkShopBuildHero(cfg);
    DkShopCatalog &catalog = s_dkShops[dkShopIndexForNpc(npc)];
    catalog.lastFailGold = gold;
    if ((uintptr_t)login >= 0x100000000) {
        catalog.lastFailStr = *(int32_t *)((uintptr_t)login + (g_offset_login_str ?: 0x4d4));
        catalog.lastFailAgi = *(int32_t *)((uintptr_t)login + (g_offset_login_agi ?: 0x4d8));
    }
    saveDkShopCatalogCache();
}

static void clearDkBuildShopBuyFail(ROLSettings *cfg, int npc) {
    syncDkShopBuildHero(cfg);
    DkShopCatalog &catalog = s_dkShops[dkShopIndexForNpc(npc)];
    catalog.lastFailGold = -1;
    catalog.lastFailStr = -1;
    catalog.lastFailAgi = -1;
    saveDkShopCatalogCache();
}

static bool findDkBuildStatTarget(const DkInventory &inventory, ROLSettings *cfg, DkGear &outTarget, bool &outUrgent) {
    outUrgent = false;
    syncDkShopBuildHero(cfg);
    DkOwnedGearSummary owned(inventory);
    owned.prefer2H = rolIsHeroTwoHandedPath(cfg);
    DkGear main = owned.equipped[0];
    DkGear offhand = owned.equipped[1];

    DkGear target;
    int bestRank = -1;
    int bestTier = 99;
    int bestMissing = 999999;

    auto consider = [&](const DkGear &item, bool fromBag) {
        if (!inventory.canPlan(item)) return;
        int miss = inventory.missing(item);
        if (miss <= 0) return;

        int rank = -1;
        int tierOrder = (int)item.tier;
        if (isBetterDkWeapon(item, main)) {
            if (!main.mainWeapon()) {
                rank = 50; // Urgent: first weapon with Skill
            } else if (fromBag) {
                rank = 38; // Already own a better weapon in bag!
            } else {
                rank = 28; // Shop upgrade weapon (stronger 1H sword or Serpent Spear)
            }
        } else if (item.kriss() && !owned.hasKriss && !offhand.kriss() && !main.twoHands && !owned.hasSerpentOrHigher) {
            rank = 42;
            tierOrder = 0;
        } else {
            int part = item.category() - 7;
            if (part >= 0 && part < 5 && isBetterDkArmor(item, owned.equipped[2 + part])) {
                if (item.excellent) {
                    rank = fromBag ? 40 : 34;
                } else {
                    rank = fromBag ? 32 : 24;
                }
                tierOrder = 0;
            }
        }
        if (rank < 0) return;
        // Prefer items whose required level is already met.
        if (item.level > inventory.level) rank -= 15;

        bool better = (rank > bestRank) ||
                      (rank == bestRank && tierOrder < bestTier) ||
                      (rank == bestRank && tierOrder == bestTier && miss < bestMissing);
        if (better) {
            bestRank = rank;
            bestTier = tierOrder;
            bestMissing = miss;
            target = item;
            outUrgent = (fromBag || rank >= 35);
        }
    };

    // 1. Real items currently in bag (exact STR/AGI requirements including +level / Excellent).
    for (uint32_t slot = 12; slot < inventory.count; ++slot) {
        consider(readDkGearPacket(inventory.items[slot]), true);
    }
    // 2. Real items scanned from Hanzo / Alex / Herald shops.
    for (const auto &shop : s_dkShops) {
        for (int i = 0; i < shop.count; ++i) {
            consider(shop.offers[i].gear, false);
        }
    }
    if (bestRank >= 0) {
        outTarget = target;
        return true;
    }

    // 3. No pending bag/shop item yet and not yet holding Crystal Sword:
    //    probe real base requirements of the next weapon tier directly from the client's MuItem database (no hardcoded stats!).
    DkWeaponTier curTier = owned.bestWeapon.mainWeapon() ? owned.bestWeapon.tier : DkWeaponTier::Starter;
    if (curTier < DkWeaponTier::CrystalSword) {
        void *templateObj = nullptr;
        for (uint32_t s = 0; s < inventory.count; ++s) {
            if ((uintptr_t)inventory.items[s] >= 0x100000000) {
                templateObj = inventory.items[s];
                break;
            }
        }
        if (templateObj) {
            for (int t = (int)curTier + 1; t <= (int)DkWeaponTier::CrystalSword; ++t) {
                DkGear nextWeapon = probeDkProgressionWeapon(templateObj, (DkWeaponTier)t);
                if (inventory.canPlan(nextWeapon) && inventory.missing(nextWeapon) > 0) {
                    outTarget = nextWeapon;
                    return true;
                }
            }
        }
    }
    return false;
}

static bool hasDkBuildPendingGearStat(void *login, ROLSettings *cfg) {
    DkInventory inventory(login, cfg);
    if (!inventory.items || inventory.str <= 0 || inventory.agi <= 0) return false;
    DkGear target;
    bool urgent = false;
    return findDkBuildStatTarget(inventory, cfg, target, urgent) && urgent;
}

static int getDkBuildStat(void *login, ROLSettings *cfg) {
    DkInventory inventory(login, cfg);
    if (!inventory.items || inventory.str <= 0 || inventory.agi <= 0) return -1;

    // Priority 1 & 2: Add STR and AGI just enough to equip target weapon/armor (read from real items; VIT/ENE untouched).
    DkGear target;
    bool urgent = false;
    if (findDkBuildStatTarget(inventory, cfg, target, urgent)) {
        return inventory.str < target.str ? 0 : 1;
    }

    // Priority 3: Sau khi đã đáp ứng đủ mốc cuối (Crystal Sword + trang bị mục tiêu),
    // cộng toàn bộ điểm còn lại vào chỉ số người dùng đã tick chọn (STR/AGI/VIT/ENE/CMD).
    int chosenStat = cfg ? (int)cfg.selectedStatType : 0;
    if (chosenStat >= 0 && chosenStat <= 4) {
        return chosenStat;
    }
    return 0;
}

static int countDkBuildBagItem(const DkInventory &inventory, int type) {
    if (!inventory.items) return 0;
    int total = 0;
    for (uint32_t slot = 12; slot < inventory.count; ++slot) {
        void *item = inventory.items[slot];
        if ((uintptr_t)item >= 0x100000000 && getItemTypeFromByteObj(item) == type) ++total;
    }
    return total;
}

static bool dkBuildNeedsShopOrQuestZen(void *login, ROLSettings *cfg) {
    if ((uintptr_t)login < 0x100000000 || !cfg) return false;
    int gold = MuLoginClient_get_Gold ? MuLoginClient_get_Gold(login) : 0;
    if (cfg.heroLevel >= 140 && !isHeroClassEvolved(s_lastKnownHeroClass) && gold < 2200000) return true;
    DkInventory inventory(login, cfg);
    if (!inventory.items) return false;
    DkOwnedGearSummary owned(inventory);
    bool needsShopItem = owned.wantsGroup(0) || owned.wantsGroup(1) || owned.wantsGroup(2) ||
                         owned.wantsGroup(3) || owned.wantsGroup(4) || owned.wantsGroup(5) ||
                         owned.wantsGroup(6) || owned.wantsGroup(7);
    return needsShopItem && gold < 180000;
}

static int s_dropFilterMuItemOffset = -1; // 0 = arg chính là MuItem, >0 = offset trường MuItem trong GroundDrop/DropEntry

static inline void *extractMuItemFromDropFilterArg(void *arg) {
    if ((uintptr_t)arg < 0x100000000) return nullptr;
    if (isValidMuItemObject(arg)) return arg;
    if (s_dropFilterMuItemOffset > 0) {
        try {
            void *inner = *(void **)((uintptr_t)arg + (size_t)s_dropFilterMuItemOffset);
            if (isValidMuItemObject(inner)) return inner;
        } catch (...) {}
    }
    return nullptr;
}

static bool (*orig_DkHelperDropFilter)(void *, void *, const void *) = nullptr;
static void (*orig_DkHelperTryLoot)(void *, const void *) = nullptr;

static void hook_DkHelperTryLoot(void *self, const void *method) {
    ROLSettings *cfg = [ROLSettings shared];
    uintptr_t helper = (self && g_offset_helperConfig) ? *(uintptr_t *)((uintptr_t)self + g_offset_helperConfig) : 0;
    if (!cfg.isBotRunning || helper < 0x100000000 ||
        !g_off_hlp_pickSelected || !g_off_hlp_pickNear) {
        if (orig_DkHelperTryLoot) orig_DkHelperTryLoot(self, method);
        return;
    }

    auto *nearby = (uint8_t *)(helper + g_off_hlp_pickNear);
    auto *selected = (uint8_t *)(helper + g_off_hlp_pickSelected);
    auto *jewels = g_off_hlp_pickJewels ? (uint8_t *)(helper + g_off_hlp_pickJewels) : nullptr;
    auto *exc = g_off_hlp_pickExcellent ? (uint8_t *)(helper + g_off_hlp_pickExcellent) : nullptr;
    auto *anc = g_off_hlp_pickAncient ? (uint8_t *)(helper + g_off_hlp_pickAncient) : nullptr;
    auto *money = g_off_hlp_pickMoney ? (uint8_t *)(helper + g_off_hlp_pickMoney) : nullptr;
    uint8_t savedNearby = *nearby, savedSelected = *selected;
    uint8_t savedJewels = jewels ? *jewels : 0;
    uint8_t savedExc = exc ? *exc : 0;
    uint8_t savedAnc = anc ? *anc : 0;
    uint8_t savedMoney = money ? *money : 0;
    *nearby = 0;
    *selected = 1;
    if (jewels) *jewels = cfg.lootJewels ? 1 : 0;
    if (exc) *exc = cfg.lootExcellent ? 1 : 0;
    if (anc) *anc = cfg.lootAncient ? 1 : 0;
    try {
        @try {
            void *lLoot = getLoginClient(self);
            int curGoldLoot = (lLoot && MuLoginClient_get_Gold) ? MuLoginClient_get_Gold(lLoot) : 0;
            bool needZenEarlyAllCls = (cfg.heroLevel > 0 && cfg.heroLevel < 150 && curGoldLoot < 250000);
            bool dkNeedZen = isDkAutoBuild(cfg) && dkBuildNeedsShopOrQuestZen(lLoot, cfg);
            if (money && (cfg.lootZen || savedNearby || needZenEarlyAllCls || dkNeedZen)) {
                *money = 1;
            }
            if (orig_DkHelperTryLoot) orig_DkHelperTryLoot(self, method);
        } @catch (id ex) {}
    } catch (...) {}
    *nearby = savedNearby;
    *selected = savedSelected;
    if (jewels) *jewels = savedJewels;
    if (exc) *exc = savedExc;
    if (anc) *anc = savedAnc;
    if (money) *money = savedMoney;
}

static bool hook_DkHelperDropFilter(void *self, void *arg, const void *method) {
    try {
        @try {
            ROLSettings *cfg = [ROLSettings shared];
            void *item = extractMuItemFromDropFilterArg(arg);
            if (cfg.isBotRunning && item) {
                int type = *(int16_t *)((uintptr_t)item + 0x10);
                int cat = (type >= 0) ? (type / 512) : -1;
                int sub = (type >= 0) ? (type % 512) : -1;
                void *login = getLoginClient(self);

                // 1. ĐỒ XỊN TOÀN CỤC (ÁP DỤNG MỌI CLASS: JEWELS, EXC, ANCIENT, RING +OPT, PENDANT +OPT, QUEST, ĐỒ QUÝ):
                // - Jewels (Bless, Soul, Life, Creation, Chaos, Harmony, Gemstone, Guardian, Refining, Box of Kundun, Lông vũ, Cụm ngọc)
                if (cfg.lootJewels) {
                    if ((cat == 14 && (sub == 11 || sub == 12 || sub == 13 || sub == 14 || sub == 16 || sub == 22 ||
                                       sub == 31 || (sub >= 41 && sub <= 44))) ||
                        (cat == 12 && (sub == 14 || sub == 15 || sub == 30 || sub == 31))) {
                        return true;
                    }
                }
                // - Excellent & Ancient
                uint8_t excFlags = MuItem_GetExcellentFlags ? MuItem_GetExcellentFlags(item) : 0;
                bool isAncient = (MuItem_GetIsAncient && MuItem_GetIsAncient(item)) ||
                                 (MuItem_GetSetOption && MuItem_GetSetOption(item) != 0);
                if (cfg.lootExcellent && excFlags != 0) return true;
                if (cfg.lootAncient && isAncient) return true;

                // - Ring +Option & Pendant +Option (bỏ qua Wizard's Ring 13:20 & Ring NV 13:10)
                if (cat == 13 && (sub == 8 || sub == 9 || sub == 12 || sub == 13 ||
                                  (sub >= 21 && sub <= 28) || sub == 38 || sub == 39)) {
                    int opt3 = MuItem_GetOption3 ? MuItem_GetOption3(item) : (*(uint8_t *)((uintptr_t)item + 0x12) & 0x03);
                    if (opt3 > 0 || excFlags != 0 || isAncient) {
                        return true;
                    }
                }

                // - Cánh / Áo choàng / Sói tinh / Chiến mã / Linh hồn / Vật phẩm Realm/Star
                if ((cat == 12 && ((sub >= 0 && sub <= 6) || (sub >= 36 && sub <= 43) || (sub >= 49 && sub <= 53))) ||
                    (cat == 13 && (sub == 14 || sub == 15 || sub == 30 || sub == 31 || sub == 37 || (sub >= 64 && sub <= 70)))) {
                    return true;
                }
                NSString *dropDispName = getItemDisplayName(item);
                if (dropDispName.length > 0 && isRealmOrStarItemName(dropDispName, (int16_t)type)) {
                    return true;
                }

                // - Vật phẩm nhiệm vụ chuyển chức Q150 (mọi class: Scroll of Emperor 14:23, Broken Sword 14:24, Tear of Elf 14:25, Soul of Wizard 14:26)
                if (cat == 14 && (sub == 23 || sub == 24 || sub == 25 || sub == 26)) {
                    if (!isHeroClassEvolved(s_lastKnownHeroClass)) {
                        DkInventory qInv(login, cfg);
                        if (qInv.items && countDkBuildBagItem(qInv, type) == 0) {
                            if (sub == 23 && s_q150Phase < 2) return true;
                            int myQSub = isHeroDarkKnightClass(cfg) ? 24 : (isHeroElfClass(cfg) ? 25 : 26);
                            if (sub == myQSub) return true;
                        }
                    }
                }

                // 2. ĐỒ BUILD ĐA CLASS (ELF / DW / MG / DL / SUM: Skill Scrolls/Orbs + Vũ khí/Giáp/Khiên/Sách mạnh hơn)
                if (!isDkAutoBuild(cfg) && rolWantsGroundDropForAllClasses(self, login, cfg, item, type)) {
                    return true;
                }

                // 3. ĐỒ BUILD DK (Lv 1–160): Satan không giới hạn, Uniria tối đa 5, Orb Impale/Death Stab, Vũ khí & Giáp nâng cấp DK
                if (isDkAutoBuild(cfg)) {
                    if (type == 13 * 512 + 1) return true; // Satan: nhặt không giới hạn
                    DkInventory inventory(login, cfg);
                    if (type == 13 * 512 + 2) {
                        // Horn of Uniria: nhặt tối đa 5 con (tính cả túi + Shop cá nhân)
                        return inventory.items && (countDkBuildBagItem(inventory, type) + countDkPShopItem(login, type, false)) < 5;
                    }
                    if (type == 12 * 512 + 13 || type == 12 * 512 + 19) {
                        // Orb of Impale (12:13) & Orb of Death Stab (12:19): nhặt nếu chưa học & chưa có trong túi
                        return isUnlearnedOrbWantedByHero(self, login, 12, sub, nil, cfg, -1, nullptr);
                    }
                    // Vũ khí & Giáp phù hợp class DK (mạnh hơn đồ đang mặc & đang có trong túi)
                    if (inventory.items && type >= 0 && (type < 4 * 512 || (type >= 7 * 512 && type < 12 * 512))) {
                        DkGear drop = readDkGear(item);
                        if (inventory.canPlan(drop)) {
                            DkOwnedGearSummary owned(inventory);
                            owned.prefer2H = rolIsHeroTwoHandedPath(cfg);
                            if (drop.kriss() && inventory.level < 20 && owned.wantsGroup(0)) return true;
                            if (drop.mainWeapon() && isBetterDkWeapon(drop, owned.bestWeapon, owned.prefer2H) &&
                                (drop.tier != DkWeaponTier::Starter || drop.excellent || inventory.canEquip(drop))) {
                                return true;
                            }
                            // Nhánh 1H: nhặt mọi kiếm 1 tay mạnh hơn tay phụ hiện tại (Blade / Double Blade / Lightning / Exc 1H Sword...)!
                            if (!owned.prefer2H && drop.oneHandSword() &&
                                isBetterDkOffhandSword(drop, owned.bestOffhand1H, inventory.level) &&
                                (drop.excellent || inventory.canEquip(drop))) {
                                return true;
                            }
                            int part = drop.category() - 7;
                            if (part >= 0 && part < 5 && isBetterDkArmor(drop, owned.bestArmor[part])) {
                                return true;
                            }
                        }
                    }
                }
            }
        } @catch (id ex) {}
    } catch (...) {}
    return orig_DkHelperDropFilter ? orig_DkHelperDropFilter(self, arg, method) : false;
}

static bool keepDkBuildGear(void *login, ROLSettings *cfg, void *packet, int selfBagSlot = -1) {
    DkInventory inventory(login, cfg);
    if (!inventory.items) return false;
    DkGear item = readDkGearPacket(packet);
    if (!inventory.canPlan(item)) return false;

    DkGear main = readDkGearPacket(inventory.items[0]);
    DkGear offhand = readDkGearPacket(inventory.items[1]);

    // Keep 1 Kriss in bag ONLY while Lv < 20 and offhand doesn't already have Kriss or a 1H sword.
    if (item.kriss()) {
        if (inventory.level >= 20 || offhand.kriss() || offhand.oneHandSword() || (main.mainWeapon() && main.tier >= DkWeaponTier::SerpentSpear)) return false;
        if (selfBagSlot >= 12) {
            for (uint32_t s = 12; s < (uint32_t)selfBagSlot && s < inventory.count; ++s) {
                if (readDkGearPacket(inventory.items[s]).kriss()) return false;
            }
        }
        return true;
    }

    // Keep better main weapon OR better offhand 1H sword (when on 1H path)!
    bool prefer2HKeep = rolIsHeroTwoHandedPath(cfg);
    if (item.mainWeapon() || (!prefer2HKeep && !main.twoHands && item.oneHandSword())) {
        bool betterMain = item.mainWeapon() && isBetterDkWeapon(item, main, prefer2HKeep);
        bool betterOff1H = (!prefer2HKeep && !main.twoHands && item.oneHandSword() && isBetterDkOffhandSword(item, offhand, inventory.level));
        if (!betterMain && !betterOff1H) return false;
        if (selfBagSlot >= 12) {
            int betterAheadCount = 0;
            int maxKeepSlots = (!prefer2HKeep && !main.twoHands && item.oneHandSword() && betterMain && betterOff1H) ? 2 : 1;
            for (uint32_t s = 12; s < inventory.count; ++s) {
                if ((int)s == selfBagSlot) continue;
                DkGear other = readDkGearPacket(inventory.items[s]);
                if (!inventory.canPlan(other)) continue;
                if (betterMain && other.mainWeapon() && isBetterDkWeapon(other, item, prefer2HKeep)) {
                    betterAheadCount++;
                } else if (!betterMain && betterOff1H && other.oneHandSword() && isBetterDkOffhandSword(other, item, inventory.level)) {
                    betterAheadCount++;
                } else if ((int)s < selfBagSlot && other.type == item.type && other.quality == item.quality &&
                           other.excellent == item.excellent && other.damage == item.damage) {
                    betterAheadCount++;
                }
                if (betterAheadCount >= maxKeepSlots) return false;
            }
        }
        return true;
    }

    // Keep better armor (Scale Luck+Opt / higher-defense Luck / class-matching Excellent) only if better than equipped and best in bag for that slot.
    int part = item.category() - 7;
    if (part >= 0 && part < 5) {
        DkGear eq = readDkGearPacket(inventory.items[2 + part]);
        if (!isBetterDkArmor(item, eq)) return false;
        if (selfBagSlot >= 12) {
            for (uint32_t s = 12; s < inventory.count; ++s) {
                if ((int)s == selfBagSlot) continue;
                DkGear other = readDkGearPacket(inventory.items[s]);
                if (!inventory.canPlan(other) || other.category() != item.category()) continue;
                if (isBetterDkArmor(other, item)) return false;
                if ((int)s < selfBagSlot && other.type == item.type && other.quality == item.quality &&
                    other.excellent == item.excellent && other.defense == item.defense) return false;
            }
        }
        return true;
    }

    return false;
}
