#pragma once

// ==============================================================================
// ROLClassBuildEngine.h
// Unified Zero-Touch Auto Build Engine (Level 1 -> 150+) for ALL 6 MU Classes:
//   - DK  (Dark Knight / Blade Knight): 1H+Kriss or 2H random path, smart Uniria+Impale vs WeaponSkill+Satan DPS decision, Death Stab Lv160
//   - ELF (Fairy Elf / Muse Elf): Bow or Crossbow random path, Arrow/Bolt +3 sync, Triple Shot -> Penetration -> Multi-Shot
//   - DW  (Dark Wizard / Soul Master): 1H Staff+Shield or 2H Staff random path, Pasi shop, Meteorite vs Flame higher-DMG auto-switch
//   - MG  (Magic Gladiator): Combat STR build targeting Fire Slash (55) with live AG (CurBP) fallback to Weapon Skill, 1H dual or 2H random path
//   - DL  (Dark Lord): Scepter + Shield, Fire Burst (61) / Fire Scream (78) / Force Wave (66)
//   - SUM (Summoner): Stick + Book offhand, Drain Life (214) -> Chain Lightning (215) -> Lightning Shock (230)
//
// Safety invariants:
//   - Every IL2CPP/MuItem access validated via isValidMuItemObject() and wrapped in C++ try { @try { ... } @catch (id) {} } catch (...) {}
//   - Zero UIKit reads off main thread, zero synthetic UITouch injection
// ==============================================================================

enum class ROLHeroClass {
    Unknown = 0,
    DK = 1,
    ELF = 2,
    DW = 3,
    MG = 4,
    DL = 5,
    SUM = 6
};

enum class ROLWeaponPath {
    OneHanded = 0, // DK: 1H+Kriss | ELF: Bow | DW: 1H Staff+Shield | MG: Dual 1H | DL: Scepter+Shield | SUM: Stick+Book
    TwoHanded = 1  // DK: 2H Spear/Sword | ELF: Crossbow | DW: 2H Staff | MG: 2H Sword | DL: Scepter+Shield | SUM: Stick+Book
};

static DkItemValue s_rolMagicPower;
static DkItemValue s_rolReqCmd;
static bool s_rolExtraItemValuesAttempted = false;

static void resolveRolExtraItemValues(Il2CppClass *itemClass) {
    if (s_rolExtraItemValuesAttempted || !itemClass) return;
    s_rolExtraItemValuesAttempted = true;
    auto typeCode = (int (*)(const void *))dlsym(RTLD_DEFAULT, "il2cpp_type_get_type");
    auto returnType = (const void *(*)(const MethodInfo *))dlsym(RTLD_DEFAULT, "il2cpp_method_get_return_type");
    if (!typeCode) return;
    auto setType = [typeCode](DkItemValue &value, const void *type) {
        int code = type ? typeCode(type) : -1;
        if (code == 2) { value.bytes = 1; value.isSigned = false; return true; }
        if (code < 4 || code > 9) return false;
        value.bytes = 1 << ((code - 4) / 2);
        value.isSigned = (code % 2 == 0);
        return true;
    };
    auto resolve = [&](DkItemValue &value, std::initializer_list<const char *> names) {
        if (value.resolved()) return;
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
    resolve(s_rolMagicPower, {"MagicPower", "MagicDamageRate", "WizardryDamage", "StaffRise", "MagicDmg", "_magicPower"});
    resolve(s_rolReqCmd, {"RequireCommand", "RequiredCommand", "ReqCommand", "RequireLeadership", "RequiredLeadership", "ReqCmd", "_requireCommand"});
}

static inline ROLHeroClass rolGetHeroClass(ROLSettings *cfg) {
    NSString *cls = (s_lastKnownHeroClass.length > 0) ? s_lastKnownHeroClass : (cfg ? cfg.characterClass : nil);
    NSString *low = cls ? [cls lowercaseString] : @"";
    if ([low containsString:@"knight"] || [low containsString:@"chiến binh"] || [low containsString:@"blade"] || [low isEqualToString:@"dk"]) return ROLHeroClass::DK;
    if ([low containsString:@"elf"] || [low containsString:@"tiên nữ"] || [low containsString:@"muse"]) return ROLHeroClass::ELF;
    if ([low containsString:@"wizard"] || [low containsString:@"soul"] || [low containsString:@"phù thủy"] || [low isEqualToString:@"dw"]) return ROLHeroClass::DW;
    if ([low containsString:@"gladiator"] || [low containsString:@"duel"] || [low containsString:@"đấu sĩ"] || [low isEqualToString:@"mg"]) return ROLHeroClass::MG;
    if ([low containsString:@"lord"] || [low containsString:@"chúa tể"] || [low isEqualToString:@"dl"]) return ROLHeroClass::DL;
    if ([low containsString:@"summon"] || [low containsString:@"thuật sĩ"] || [low isEqualToString:@"sum"]) return ROLHeroClass::SUM;
    if (cfg && isHeroDarkKnightClass(cfg)) return ROLHeroClass::DK;
    if (cfg && isHeroElfClass(cfg)) return ROLHeroClass::ELF;
    return ROLHeroClass::Unknown;
}

static inline NSString *rolHeroClassShortCode(ROLHeroClass cls) {
    switch (cls) {
        case ROLHeroClass::DK:  return @"DK";
        case ROLHeroClass::ELF: return @"ELF";
        case ROLHeroClass::DW:  return @"DW";
        case ROLHeroClass::MG:  return @"MG";
        case ROLHeroClass::DL:  return @"DL";
        case ROLHeroClass::SUM: return @"SUM";
        default:                return @"UNK";
    }
}

static inline bool rolIsMagicClass(ROLHeroClass cls) {
    return cls == ROLHeroClass::DW || cls == ROLHeroClass::SUM || cls == ROLHeroClass::DL;
}

static inline NSString *rolSanitizedHeroFileKey(ROLSettings *cfg) {
    NSString *hero = (cfg && cfg.characterName.length > 0) ? cfg.characterName : @"default";
    NSMutableString *safe = [NSMutableString string];
    for (NSUInteger i = 0; i < hero.length; i++) {
        unichar ch = [hero characterAtIndex:i];
        if ((ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') || (ch >= '0' && ch <= '9') || ch == '_' || ch == '-') {
            [safe appendFormat:@"%C", ch];
        }
    }
    return safe.length > 0 ? safe : @"default";
}

// ==============================================================================
// RANDOM PERSISTENT WEAPON PATH (1H vs 2H, ELF: BOW vs CROSSBOW) PER CHARACTER
// Rolled once on first entry, saved to disk so relogin preserves the hero's path!
// ==============================================================================
static ROLWeaponPath rolGetOrRollHeroWeaponPath(ROLSettings *cfg) {
    ROLHeroClass cls = rolGetHeroClass(cfg);
    if (cls == ROLHeroClass::DL || cls == ROLHeroClass::SUM) {
        return ROLWeaponPath::OneHanded; // DL: Scepter+Shield, SUM: Stick+Book
    }
    NSString *heroKey = rolSanitizedHeroFileKey(cfg);
    static NSString *s_cachedHeroKey = nil;
    static int s_cachedPath = -1;
    if (s_cachedPath >= 0 && [s_cachedHeroKey isEqualToString:heroKey]) {
        return (ROLWeaponPath)s_cachedPath;
    }

    NSString *pathFile = [getContainerDocumentsPath() stringByAppendingPathComponent:@"rol_weapon_paths.json"];
    NSMutableDictionary *dict = [NSMutableDictionary dictionary];
    NSData *raw = [NSData dataWithContentsOfFile:pathFile];
    if (raw) {
        id parsed = [NSJSONSerialization JSONObjectWithData:raw options:0 error:nil];
        if ([parsed isKindOfClass:[NSDictionary class]]) {
            [dict addEntriesFromDictionary:parsed];
        }
    }

    NSNumber *saved = dict[heroKey];
    int chosen = -1;
    if ([saved isKindOfClass:[NSNumber class]]) {
        chosen = ([saved intValue] == 1) ? 1 : 0;
    } else {
        NSString *udKey = [@"ROL_HeroWeaponPath_" stringByAppendingString:heroKey];
        NSUserDefaults *ud = [NSUserDefaults standardUserDefaults];
        if ([ud objectForKey:udKey]) {
            chosen = ([ud integerForKey:udKey] == 1) ? 1 : 0;
        } else {
            chosen = (int)arc4random_uniform(2);
            [ud setInteger:chosen forKey:udKey];
            [ud synchronize];
        }
        dict[heroKey] = @(chosen);
        NSData *outData = [NSJSONSerialization dataWithJSONObject:dict options:0 error:nil];
        if (outData) [outData writeToFile:pathFile atomically:YES];
        NSString *desc = @"1H";
        if (cls == ROLHeroClass::ELF) desc = (chosen == 0) ? @"Cung (Bow)" : @"Nỏ (Crossbow)";
        else if (cls == ROLHeroClass::DW) desc = (chosen == 0) ? @"Gậy 1 Tay + Khiên" : @"Gậy 2 Tay";
        else desc = (chosen == 0) ? @"Vũ khí 1 Tay (1H)" : @"Vũ khí 2 Tay (2H)";
        ROL_Log(@"[ROL ClassBuild] 🎲 Random lộ trình vũ khí cho [%@ - %@]: %@",
                heroKey, rolHeroClassShortCode(cls), desc);
    }

    s_cachedHeroKey = [heroKey copy];
    s_cachedPath = chosen;
    return (ROLWeaponPath)chosen;
}

// ==============================================================================
// CLASS-SPECIFIC ITEM TIER & ELIGIBILITY TABLES
// ==============================================================================
static inline bool rolIsSumStickSub(int sub) {
    return (sub >= 14 && sub <= 20) || sub == 34; // Mystery(14)..Lilium(20), Chromatic(34)
}

static inline bool rolIsSumBookSub(int sub) {
    return (sub == 21 || sub == 22 || sub == 23); // Book of Sahamutt(21), Neil(22), Lagle(23)
}

static inline bool rolIsDwStaffTwoHanded(int sub) {
    // 1H Staffs: Skull(0), Angelic(1), Serpent(2), Thunder(3), Legendary(5), Kundun(9), Platina(12), Grand Viper(11)...
    // 2H Staffs: Gorgon(4), Resurrection(6), Chaos Lightning(7), Destruction(8), Dragon Soul(10), Imperial(13)...
    return (sub == 4 || sub == 6 || sub == 7 || sub == 8 || sub == 10 || sub == 13);
}

static inline int rolGetMgArmorTier(int sub) {
    if (sub == 15) return 5; // Storm Crow
    if (sub == 20) return 7; // Thunder Hawk
    if (sub == 23) return 9; // Hurricane
    if (sub == 32) return 11; // Volcano
    if (sub == 37) return 12; // Valiant
    if (sub == 47) return 13; // Destructive / Phantom
    // MG can also wear DK/DW armor sets (except Helm!)
    int dk = getDkShopArmorTier(sub);
    if (dk > 0) return dk;
    int dw = getDwArmorTier(sub);
    return dw;
}

static inline int rolGetDlArmorTier(int sub) {
    if (sub == 5) return 1;  // Leather
    if (sub == 0) return 2;  // Bronze
    if (sub == 6) return 3;  // Scale
    if (sub == 25) return 4; // Light Plate
    if (sub == 26) return 6; // Adamantine
    if (sub == 27) return 8; // Dark Steel
    if (sub == 28) return 10; // Dark Master
    if (sub == 33) return 12; // Sunlight
    if (sub == 38 || sub == 51) return 13; // Glorious / Royal
    return 0;
}

static inline int rolGetSumArmorTier(int sub) {
    if (sub == 39) return 2; // Violent Wind
    if (sub == 40) return 4; // Red Wing
    if (sub == 41) return 6; // Ancient
    if (sub == 42) return 8; // Black Rose
    if (sub == 43) return 10; // Aura
    if (sub == 44) return 12; // Lilium
    if (sub == 53) return 13; // Succubus
    return 0;
}

static inline bool rolIsShieldForClass(ROLHeroClass cls, int sub) {
    if (sub < 0 || sub > 21) return false;
    if (cls == ROLHeroClass::DW) {
        // DW Shields: Small(0), Horn(1), Kite(2), Elven(3), Buckler(4), Skull(6), Spiked(7), Tower(8), Legendary(14), Grand Soul(15)
        return (sub == 0 || sub == 1 || sub == 2 || sub == 3 || sub == 4 ||
                sub == 6 || sub == 7 || sub == 8 || sub == 14 || sub == 15);
    }
    if (cls == ROLHeroClass::DL) {
        return (sub <= 13 || sub == 16); // Standard shields + Elemental/Spiked/Dragon Slayer/etc.
    }
    if (cls == ROLHeroClass::DK || cls == ROLHeroClass::MG) {
        return (sub <= 13 || sub == 16);
    }
    return false;
}

static inline bool rolIsGearForClass(ROLHeroClass cls, int cat, int sub) {
    if (cat < 0 || sub < 0) return false;
    switch (cls) {
        case ROLHeroClass::DK:
            if (cat == 6) return rolIsShieldForClass(cls, sub);
            return isDkBuildClassGear(cat, sub);
        case ROLHeroClass::ELF:
            if (cat == 4) return !isQuiverItem((int16_t)(cat * 512 + sub), NULL);
            if (cat >= 7 && cat <= 11) return getElfArmorTier(sub) > 0;
            return false;
        case ROLHeroClass::DW:
            if (cat == 5) return !rolIsSumStickSub(sub) && !rolIsSumBookSub(sub);
            if (cat == 6) return rolIsShieldForClass(cls, sub);
            if (cat >= 7 && cat <= 11) return getDwArmorTier(sub) > 0;
            return false;
        case ROLHeroClass::MG:
            if (cat == 0 || cat == 1) return true; // All swords (incl. MG swords 18,21,23,25,28,31) & axes
            if (cat == 2) return sub <= 6; // Maces
            if (cat == 3) return sub <= 10; // Spears
            if (cat == 6) return rolIsShieldForClass(cls, sub);
            if (cat >= 8 && cat <= 11) return rolGetMgArmorTier(sub) > 0; // MG HAS NO HELM (cat 7)!
            return false;
        case ROLHeroClass::DL:
            if (cat == 2) return (sub >= 8 && sub <= 18); // Scepters
            if (cat == 0) return (sub <= 5 && !isWeaponTwoHanded(0, sub)); // Low starter 1H swords fallback
            if (cat == 6) return rolIsShieldForClass(cls, sub);
            if (cat >= 7 && cat <= 11) return rolGetDlArmorTier(sub) > 0;
            return false;
        case ROLHeroClass::SUM:
            if (cat == 5) return rolIsSumStickSub(sub) || rolIsSumBookSub(sub);
            if (cat >= 7 && cat <= 11) return rolGetSumArmorTier(sub) > 0;
            return false;
        default:
            return false;
    }
}

static inline int rolGetArmorTierForClass(ROLHeroClass cls, int sub) {
    switch (cls) {
        case ROLHeroClass::DK:  return getDkShopArmorTier(sub);
        case ROLHeroClass::ELF: return getElfArmorTier(sub);
        case ROLHeroClass::DW:  return getDwArmorTier(sub);
        case ROLHeroClass::MG:  return rolGetMgArmorTier(sub);
        case ROLHeroClass::DL:  return rolGetDlArmorTier(sub);
        case ROLHeroClass::SUM: return rolGetSumArmorTier(sub);
        default:                return 0;
    }
}

// ==============================================================================
// UNIVERSAL ITEM SNAPSHOT & SMART SCORER (DMG + SKILL + LUCK + OPT + EXC + PATH)
// ==============================================================================
struct ROLGearItem {
    int type = -1;
    int cat = -1, sub = -1;
    int str = 0, agi = 0, vit = 0, ene = 0, cmd = 0, reqLevel = 0;
    int itemLevel = 0;
    int defense = -1, damage = -1, magicPower = -1, skillId = -1;
    int price = -1, width = 1, height = 1;
    bool skill = false, luck = false, excellent = false, ancient = false, twoHands = false;
    bool eligible = false;
    int option = 0;
    int excBitCount = 0;

    bool isWeapon(ROLHeroClass cls) const {
        if (!eligible || type < 0) return false;
        if (cls == ROLHeroClass::ELF) return cat == 4 && !isQuiverItem((int16_t)type, NULL);
        if (cls == ROLHeroClass::DW) return cat == 5 && !rolIsSumStickSub(sub) && !rolIsSumBookSub(sub);
        if (cls == ROLHeroClass::SUM) return cat == 5 && rolIsSumStickSub(sub);
        if (cls == ROLHeroClass::DL) return (cat == 2 && sub >= 8) || (cat == 0 && sub <= 5);
        return (cat >= 0 && cat <= 3);
    }
    bool isOffhand(ROLHeroClass cls) const {
        if (!eligible || type < 0) return false;
        if (cls == ROLHeroClass::SUM) return cat == 5 && rolIsSumBookSub(sub);
        if (cls == ROLHeroClass::DW || cls == ROLHeroClass::DL) return cat == 6 && rolIsShieldForClass(cls, sub);
        if (cls == ROLHeroClass::MG) return (cat == 0 || cat == 1) && !twoHands;
        if (cls == ROLHeroClass::DK) return (cat == 0 && !twoHands); // Kriss (Lv<20) or 1H Sword (Blade / Exc 1H Sword Lv20+)
        return false;
    }
    bool isArmor(ROLHeroClass cls) const {
        if (!eligible || type < 0) return false;
        if (cls == ROLHeroClass::MG) return (cat >= 8 && cat <= 11); // No helm
        return (cat >= 7 && cat <= 11);
    }
    int equipSlot(ROLHeroClass cls) const {
        if (isArmor(cls)) return cat - 5; // 7->2(Helm), 8->3(Armor), 9->4(Pants), 10->5(Gloves), 11->6(Boots)
        if (cls == ROLHeroClass::ELF && cat == 4) return isCrossbowSub(sub) ? 0 : 1;
        if (isOffhand(cls) && !isWeapon(cls)) return 1;
        if (isWeapon(cls)) return 0;
        return -1;
    }
};

struct ROLHeroState {
    void **items = nullptr;
    uint32_t count = 0;
    ROLHeroClass cls = ROLHeroClass::Unknown;
    ROLWeaponPath path = ROLWeaponPath::OneHanded;
    int str = 0, agi = 0, vit = 0, ene = 0, cmd = 0, level = 0;
    int curBp = 0, maxBp = 0, curMp = 0, maxMp = 0;
    int gold = 0;

    ROLHeroState(void *login, ROLSettings *cfg) {
        cls = rolGetHeroClass(cfg);
        path = rolGetOrRollHeroWeaponPath(cfg);
        level = cfg ? (int)cfg.heroLevel : 0;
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
        cmd = g_offset_login_cmd ? *(int32_t *)((uintptr_t)login + g_offset_login_cmd) : 0;
        curBp = g_offset_login_curBp ? *(int32_t *)((uintptr_t)login + g_offset_login_curBp) : 0;
        maxBp = g_offset_login_maxBp ? *(int32_t *)((uintptr_t)login + g_offset_login_maxBp) : 0;
        curMp = g_offset_login_curMp ? *(int32_t *)((uintptr_t)login + g_offset_login_curMp) : 0;
        maxMp = g_offset_login_maxMp ? *(int32_t *)((uintptr_t)login + g_offset_login_maxMp) : 0;
        gold = MuLoginClient_get_Gold ? MuLoginClient_get_Gold(login) : 0;
    }

    bool canPlan(const ROLGearItem &it) const {
        if (!it.eligible || it.reqLevel > 220) return false;
        if (cls == ROLHeroClass::DK || cls == ROLHeroClass::ELF) {
            if (it.vit > vit || it.ene > ene) return false;
        }
        return true;
    }

    bool canEquip(const ROLGearItem &it) const {
        if (!it.eligible) return false;
        if (it.reqLevel > 0 && level > 0 && level < it.reqLevel) return false;
        if (it.str > 0 && str < it.str) return false;
        if (it.agi > 0 && agi < it.agi) return false;
        if (it.vit > 0 && vit < it.vit) return false;
        if (it.ene > 0 && ene < it.ene) return false;
        if (cls == ROLHeroClass::DL && it.cmd > 0 && cmd < it.cmd) return false;
        return true;
    }

    int missingPoints(const ROLGearItem &it) const {
        int m = MAX(it.str - str, 0) + MAX(it.agi - agi, 0);
        if (cls == ROLHeroClass::DW || cls == ROLHeroClass::SUM || cls == ROLHeroClass::DL || cls == ROLHeroClass::MG) {
            m += MAX(it.ene - ene, 0);
        }
        if (cls == ROLHeroClass::DL) m += MAX(it.cmd - cmd, 0);
        return m;
    }
};

static ROLGearItem rolReadMuItem(void *muItem, ROLHeroClass cls, void *packet = nullptr) {
    ROLGearItem item;
    if (!isValidMuItemObject(muItem)) return item;
    try {
        @try {
            uintptr_t addr = (uintptr_t)muItem;
            item.type = *(int16_t *)(addr + 0x10);
            if (item.type < 0) return item;
            item.cat = item.type / 512;
            item.sub = item.type % 512;
            if (!rolIsGearForClass(cls, item.cat, item.sub)) return item;
            resolveRolExtraItemValues(s_itemClass);

            const uint8_t *raw = ((uintptr_t)packet >= 0x100000000) ? ((const uint8_t *)packet + 0x20) : nullptr;
            int flags = raw ? raw[1] : *(uint8_t *)(addr + 0x12);
            item.itemLevel = MuItem_GetLevel ? MuItem_GetLevel(muItem) : ((flags >> 3) & 15);
            item.skill = MuItem_GetHasSkillOption ? MuItem_GetHasSkillOption(muItem) : ((flags & 0x80) != 0);
            item.luck = MuItem_GetHasLuckOption ? MuItem_GetHasLuckOption(muItem) : ((flags & 4) != 0);
            item.option = MuItem_GetOption3 ? MuItem_GetOption3(muItem) : ((flags & 3) + ((raw && (raw[3] & 0x40)) ? 4 : 0));
            uint8_t exc = MuItem_GetExcellentFlags ? MuItem_GetExcellentFlags(muItem) : (raw ? (raw[3] & 0x3f) : 0);
            item.excellent = (exc != 0);
            item.excBitCount = __builtin_popcount((unsigned int)exc);
            item.ancient = (MuItem_GetIsAncient && MuItem_GetIsAncient(muItem)) ||
                           (MuItem_GetSetOption && MuItem_GetSetOption(muItem) != 0) ||
                           (raw && ((raw[4] & 0x0F) != 0));

            bool safeRaw = (s_muItemInstanceSize >= 0x6c);
            item.str = s_dkReqStr.resolved() ? s_dkReqStr.read(muItem, safeRaw ? *(int32_t *)(addr + 0x54) : 0) : (safeRaw ? *(int32_t *)(addr + 0x54) : 0);
            item.agi = s_dkReqAgi.resolved() ? s_dkReqAgi.read(muItem, safeRaw ? *(int32_t *)(addr + 0x58) : 0) : (safeRaw ? *(int32_t *)(addr + 0x58) : 0);
            item.ene = s_dkReqEne.resolved() ? s_dkReqEne.read(muItem, safeRaw ? *(int32_t *)(addr + 0x5c) : 0) : (safeRaw ? *(int32_t *)(addr + 0x5c) : 0);
            item.vit = s_dkReqVit.read(muItem, 0);
            item.cmd = s_rolReqCmd.read(muItem, 0);
            item.reqLevel = s_dkReqLvl.resolved() ? s_dkReqLvl.read(muItem, safeRaw ? *(int32_t *)(addr + 0x68) : 0) : (safeRaw ? *(int32_t *)(addr + 0x68) : 0);
            item.price = s_dkBuyPrice.read(muItem, -1);
            item.width = MAX(1, s_dkWidth.read(muItem, 1));
            item.height = MAX(1, s_dkHeight.read(muItem, 1));
            item.eligible = (item.str >= 0 && item.agi >= 0 && item.ene >= 0 && item.vit >= 0 && item.reqLevel >= 0);

            if (item.cat <= 5) {
                bool def2H = (item.cat == 5) ? rolIsDwStaffTwoHanded(item.sub) : isWeaponTwoHanded(item.cat, item.sub);
                if (item.cat == 4) def2H = false;
                if (item.cat == 5 && (rolIsSumStickSub(item.sub) || rolIsSumBookSub(item.sub))) def2H = false;
                item.twoHands = s_dkTwoHands.read(muItem, def2H ? 1 : 0) != 0;
                int mn = s_dkMinDamage.read(muItem, -1), mx = s_dkMaxDamage.read(muItem, -1);
                if (mn >= 0 && mx >= mn) item.damage = mn + mx;
                item.magicPower = s_rolMagicPower.read(muItem, -1);
                item.skillId = item.skill ? s_dkWeaponSkill.read(muItem, -1) : -1;
            } else {
                item.defense = s_dkDefense.read(muItem, -1);
            }
        } @catch (id ex) {}
    } catch (...) {}
    return item;
}

// Zero-allocation, pure-byte item decoder (ZERO MuItem_FromPacket, ZERO IL2CPP calls, safe in hot loops & drop filters!)
static ROLGearItem rolReadPacketFast(void *packet, ROLHeroClass cls) {
    ROLGearItem it;
    int16_t type = ((uintptr_t)packet >= 0x100000000) ? getItemTypeFromByteObj(packet) : -1;
    if (type < 0 || type >= 12 * 512) return it;
    int cat = type / 512, sub = type % 512;
    if (!rolIsGearForClass(cls, cat, sub)) return it;
    const uint8_t *raw = (const uint8_t *)((uintptr_t)packet + 0x20);
    it.type = type;
    it.cat = cat;
    it.sub = sub;
    it.itemLevel = (raw[1] >> 3) & 0x0F;
    it.skill = (raw[1] & 0x80) != 0;
    it.luck = (raw[1] & 0x04) != 0;
    it.option = (raw[1] & 0x03) + ((raw[3] & 0x40) ? 4 : 0);
    uint8_t exc = raw[3] & 0x3F;
    it.excellent = (exc != 0);
    it.excBitCount = __builtin_popcount((unsigned int)exc);
    it.ancient = (raw[4] & 0x0F) != 0;
    it.twoHands = (cat == 5) ? rolIsDwStaffTwoHanded(sub) : isWeaponTwoHanded(cat, sub);
    if (cat == 4) it.twoHands = false;
    if (cat == 5 && (rolIsSumStickSub(sub) || rolIsSumBookSub(sub))) it.twoHands = false;
    it.eligible = true;
    return it;
}

static ROLGearItem rolReadPacket(void *packet, ROLHeroClass cls) {
    int16_t type = ((uintptr_t)packet >= 0x100000000) ? getItemTypeFromByteObj(packet) : -1;
    if (type < 0) return {};
    if (!s_muItemIsValueType && MuItem_FromPacket && isCurrentThreadIl2CppAttached() && type < 12 * 512) {
        try {
            @try {
                void *mu = MuItem_FromPacket(packet, 0);
                if (isValidMuItemObject(mu)) {
                    ROLGearItem it = rolReadMuItem(mu, cls, packet);
                    if (it.type == type) return it;
                }
            } @catch (id ex) {}
        } catch (...) {}
    }
    ROLGearItem fallback;
    fallback.type = type;
    fallback.cat = type / 512;
    fallback.sub = type % 512;
    if (!rolIsGearForClass(cls, fallback.cat, fallback.sub)) return {};
    const uint8_t *raw = (const uint8_t *)((uintptr_t)packet + 0x20);
    fallback.itemLevel = (raw[1] >> 3) & 0x0F;
    fallback.skill = (raw[1] & 0x80) != 0;
    fallback.luck = (raw[1] & 0x04) != 0;
    fallback.option = (raw[1] & 0x03) + ((raw[3] & 0x40) ? 4 : 0);
    uint8_t exc = raw[3] & 0x3F;
    fallback.excellent = (exc != 0);
    fallback.excBitCount = __builtin_popcount((unsigned int)exc);
    fallback.ancient = (raw[4] & 0x0F) != 0;
    fallback.twoHands = (fallback.cat == 5) ? rolIsDwStaffTwoHanded(fallback.sub) : isWeaponTwoHanded(fallback.cat, fallback.sub);
    getByteObjItemRequirements(packet, &fallback.str, &fallback.agi, &fallback.ene, &fallback.reqLevel, &fallback.skill);
    fallback.eligible = true;
    return fallback;
}

static int rolScoreWeapon(const ROLGearItem &w, ROLHeroClass cls, ROLWeaponPath path) {
    if (!w.isWeapon(cls)) return -1;
    int score = 100;

    // 1. Base Power (Real DMG / MagicPower from MuItem, fallback to sub tier)
    if (cls == ROLHeroClass::DW || cls == ROLHeroClass::SUM) {
        int mp = (w.magicPower > 0) ? w.magicPower : ((w.damage > 0) ? w.damage : (20 + w.sub * 14));
        score += mp * 6;
    } else if (cls == ROLHeroClass::ELF) {
        score += getElfBowBasePowerRank(w.sub) * 2;
        if (w.damage > 0) score += w.damage * 3;
    } else {
        int dmg = (w.damage > 0) ? w.damage : (25 + w.sub * 12 + (w.cat == 3 ? 20 : 0));
        score += dmg * 5;
    }

    // 2. Enhancement Level (+0..+15)
    score += w.itemLevel * 28;
    if (w.itemLevel >= 7) score += (MIN(w.itemLevel, 9) - 6) * 24;
    if (w.itemLevel >= 10) score += (w.itemLevel - 9) * 40;

    // 3. Skill / Luck / Option / Excellent / Ancient
    if (cls == ROLHeroClass::DK || cls == ROLHeroClass::ELF || cls == ROLHeroClass::MG || cls == ROLHeroClass::DL) {
        if (w.skill) score += 260;
    }
    if (w.luck) score += 65;
    score += w.option * 22;
    if (w.excellent) score += 380 + w.excBitCount * 140;
    if (w.ancient) score += 650;

    // 4. Random Weapon Path Preference (guides normal & shop progression cleanly; Exc/much stronger drops still win)
    if (cls == ROLHeroClass::ELF) {
        bool isXbow = isCrossbowSub(w.sub);
        bool matchesPath = (path == ROLWeaponPath::TwoHanded) ? isXbow : !isXbow;
        if (matchesPath) score += 110;
    } else if (cls == ROLHeroClass::DW || cls == ROLHeroClass::MG || cls == ROLHeroClass::DK) {
        bool matchesPath = (path == ROLWeaponPath::TwoHanded) ? w.twoHands : !w.twoHands;
        if (matchesPath) score += 95;
    }
    // DL strongly prefers Scepters over starter swords
    if (cls == ROLHeroClass::DL && w.cat == 2 && w.sub >= 8) score += 250;
    return score;
}

static bool rolIsBetterWeapon(const ROLGearItem &cand, const ROLGearItem &cur, ROLHeroClass cls, ROLWeaponPath path) {
    if (!cand.isWeapon(cls)) return false;
    if (!cur.isWeapon(cls)) return true;
    // Never replace Excellent/Ancient with normal unless candidate has drastically higher raw power (+60%+)
    if ((cur.excellent || cur.ancient) && !cand.excellent && !cand.ancient) return false;
    if ((cand.excellent || cand.ancient) && !cur.excellent && !cur.ancient) {
        // For physical classes needing Skill, require skill if cur has skill and cand doesn't (unless Ancient)
        if ((cls == ROLHeroClass::DK || cls == ROLHeroClass::ELF || cls == ROLHeroClass::MG) &&
            cur.skill && !cand.skill && !cand.ancient) {
            return rolScoreWeapon(cand, cls, path) > rolScoreWeapon(cur, cls, path) + 120;
        }
        return true;
    }
    return rolScoreWeapon(cand, cls, path) > rolScoreWeapon(cur, cls, path);
}

static int rolScoreOffhand(const ROLGearItem &o, ROLHeroClass cls) {
    if (!o.isOffhand(cls)) return -1;
    int def = (o.defense > 0) ? o.defense : (10 + o.sub * 5);
    int dmg = (o.damage > 0) ? o.damage : (o.magicPower > 0 ? o.magicPower : 0);
    int score = 80 + def * 5 + dmg * 4 + o.itemLevel * 22 + o.option * 18 + (o.luck ? 50 : 0);
    if (o.skill && cls == ROLHeroClass::MG) score += 180;
    if (o.excellent) score += 340 + o.excBitCount * 120;
    if (o.ancient) score += 550;
    return score;
}

static int rolScoreArmor(const ROLGearItem &a, ROLHeroClass cls) {
    if (!a.isArmor(cls)) return -1;
    int def = (a.defense > 0) ? a.defense : (rolGetArmorTierForClass(cls, a.sub) * 16 + a.itemLevel * 3 + a.option * 4);
    int score = 60 + def * 6 + rolGetArmorTierForClass(cls, a.sub) * 30 + a.itemLevel * 20 + a.option * 16;
    if (a.luck) score += 55;
    if (a.excellent) score += 420 + a.excBitCount * 130;
    if (a.ancient) score += 700;
    return score;
}

static bool rolIsBetterArmor(const ROLGearItem &cand, const ROLGearItem &cur, ROLHeroClass cls) {
    if (!cand.isArmor(cls)) return false;
    if ((cur.excellent || cur.ancient) && !cand.excellent && !cand.ancient) return false;
    if ((cand.excellent || cand.ancient) && !cur.excellent && !cur.ancient) return true;
    if (cur.type < 0) return true;
    // Normal armor: prefer Luck + higher Defense/Score
    if (!cand.excellent && !cand.ancient && cur.luck && !cand.luck) {
        int cDef = (cand.defense > 0) ? cand.defense : (rolGetArmorTierForClass(cls, cand.sub) * 16 + cand.itemLevel * 3);
        int qDef = (cur.defense > 0) ? cur.defense : (rolGetArmorTierForClass(cls, cur.sub) * 16 + cur.itemLevel * 3);
        if (cDef <= qDef + 10) return false;
    }
    return rolScoreArmor(cand, cls) > rolScoreArmor(cur, cls);
}

// ==============================================================================
// SMART DK COMBAT DECISION: UNIRIA + IMPALE + SPEAR vs WEAPON SKILL + SATAN
// Priority: Whichever deals higher effective DPS; if Weapon+Satan damage is NOT
// substantially higher (>20% over Uniria's mobility-adjusted score), Uniria wins
// because faster running speed kills more monsters per minute!
// ==============================================================================
struct ROLDkCombatChoice {
    bool useImpaleUniria = false;
    int desiredWeaponSlot = 0; // 0 = already equipped main, >= 12 = bag slot to swap in
    int spearSlot = -1;
    int bestNonSpearSlot = -1;
};

static ROLDkCombatChoice rolEvaluateDkCombatCombo(void *self, void *login, ROLSettings *cfg) {
    ROLDkCombatChoice res;
    if (!self || (uintptr_t)login < 0x100000000 || !cfg) return res;
    DkInventory inv(login, cfg);
    if (!inv.items) return res;

    bool knowsDeathStab = (GameBootstrap_SkillIndexOf && GameBootstrap_SkillIndexOf(self, 43) >= 0);
    if (knowsDeathStab) return res; // Death Stab Lv160+ always takes priority!

    bool knowsImpale = (GameBootstrap_SkillIndexOf && GameBootstrap_SkillIndexOf(self, 47) >= 0);
    bool targetNoHorn = [cfg.currentMapName containsString:@"Atlans"] || [cfg.targetMapName containsString:@"Atlans"] ||
                        [cfg.currentMapName localizedCaseInsensitiveContainsString:@"Tarkan"] ||
                        [cfg.targetMapName localizedCaseInsensitiveContainsString:@"Tarkan"] ||
                        [cfg.currentMapName localizedCaseInsensitiveContainsString:@"Icarus"] ||
                        [cfg.targetMapName localizedCaseInsensitiveContainsString:@"Icarus"];
    bool uniriaMapOk = isDkUniriaAllowed(self) && !targetNoHorn;
    if (!knowsImpale || !uniriaMapOk) return res;

    // Check Uniria & Satan availability across Slot 8, Bag, and Personal Shop
    bool hasUniria = false, hasSatan = false;
    void *s8 = inv.items[8];
    if ((uintptr_t)s8 >= 0x100000000 && ((const uint8_t *)s8)[0x22] > 0) {
        int16_t t8 = getItemTypeFromByteObj(s8);
        if (t8 == 13 * 512 + 2) hasUniria = true;
        else if (t8 == 13 * 512 + 1) hasSatan = true;
    }
    if (!hasUniria) hasUniria = (countDkBuildBagItem(inv, 13 * 512 + 2) + countDkPShopItem(login, 13 * 512 + 2, true)) > 0;
    if (!hasSatan) hasSatan = (countDkBuildBagItem(inv, 13 * 512 + 1) + countDkPShopItem(login, 13 * 512 + 1, true)) > 0;
    if (!hasUniria) return res;

    // Find best equippable Spear (for Impale) and best equippable overall Weapon (for Weapon Skill + Satan)
    int bestSpearDmg = -1, bestSpearSlot = -1;
    int bestOtherDmg = -1, bestOtherSlot = -1;

    auto effDmgOf = [](const DkGear &g) -> int {
        int base = (g.damage > 0) ? g.damage : (35 + (int)g.tier * 28 + g.itemLevel * 6);
        base += g.option * 4 + (g.luck ? 8 : 0) + (g.excellent ? 32 : 0);
        return base;
    };

    // Fast pure-byte weapon scan (ZERO MuItem_FromPacket inside 0.75s combat tick!)
    for (uint32_t s = 0; s < inv.count; ++s) {
        if (s > 1 && s < 12) continue;
        void *pkt = inv.items[s];
        if ((uintptr_t)pkt < 0x100000000) continue;
        int16_t t = getItemTypeFromByteObj(pkt);
        if (t < 0 || t >= 4 * 512) continue;
        int cat = t / 512, sub = t % 512;
        if (!isDkBuildClassGear(cat, sub) || t == 0) continue;
        const uint8_t *raw = (const uint8_t *)((uintptr_t)pkt + 0x20);
        bool hasSk = (raw[1] & 0x80) != 0;
        if (!hasSk) continue;
        if (s >= 12 && !canHeroCurrentlyEquipByteObj(login, cfg, pkt, NULL, NULL)) continue;
        int iLvl = (raw[1] >> 3) & 0x0F;
        bool hasLk = (raw[1] & 0x04) != 0;
        int opt3 = (raw[1] & 0x03) + ((raw[3] & 0x40) ? 4 : 0);
        bool isExc = (raw[3] & 0x3F) != 0;
        DkWeaponTier tier = getDkWeaponTier(t, nil);
        int d = 35 + (int)tier * 28 + sub * 3 + iLvl * 6 + opt3 * 4 + (hasLk ? 8 : 0) + (isExc ? 32 : 0);
        if (cat == 3) {
            if (d > bestSpearDmg) { bestSpearDmg = d; bestSpearSlot = (int)s; }
        } else {
            if (d > bestOtherDmg) { bestOtherDmg = d; bestOtherSlot = (int)s; }
        }
    }

    res.spearSlot = bestSpearSlot;
    res.bestNonSpearSlot = bestOtherSlot;
    if (bestSpearSlot < 0) return res;

    // Effective DPS comparison:
    // - Uniria + Impale gets 1.25x mobility clear-speed factor (runs fast between mobs!)
    // - Walking Weapon Skill + Satan gets 1.30x Satan raw damage boost
    // - Weapon Skill + Satan ONLY beats Uniria + Impale if its effective score is > 20% higher ("dmg to hơn hẳn")!
    float impaleEff = (float)bestSpearDmg * 1.25f;
    float satanEff = (bestOtherSlot >= 0) ? ((float)bestOtherDmg * (hasSatan ? 1.30f : 1.00f)) : 0.0f;

    if (bestOtherSlot >= 0 && satanEff > impaleEff * 1.20f) {
        res.useImpaleUniria = false;
        res.desiredWeaponSlot = bestOtherSlot;
    } else {
        res.useImpaleUniria = true;
        res.desiredWeaponSlot = bestSpearSlot;
    }
    return res;
}

// ==============================================================================
// MULTI-CLASS SKILL SCROLL / ORB RESOLUTION (CAT 12 + CAT 15)
// ==============================================================================
static bool rolResolveClassSkillItemInfo(int cat, int sub, NSString *itemName, ROLSettings *cfg, int heroEne,
                                         int *outSkillId, int *outReqLvl, int *outReqEne, bool *outReqClass2) {
    if (outSkillId) *outSkillId = -1;
    if (outReqLvl) *outReqLvl = 0;
    if (outReqEne) *outReqEne = 0;
    if (outReqClass2) *outReqClass2 = false;
    if (!cfg || (cat != 12 && cat != 15)) return false;

    ROLHeroClass cls = rolGetHeroClass(cfg);
    NSString *nm = itemName ? [itemName lowercaseString] : @"";
    if (nm.length == 0) {
        NSString *byType = getItemNameByType((int16_t)(cat * 512 + sub));
        if (byType) nm = [byType lowercaseString];
    }

    int skId = -1, reqLvl = 0, reqEne = 0;
    bool reqC2 = false;

    if (cls == ROLHeroClass::DW && cat == 15) {
        // Riêng DW: hỗ trợ TOÀN BỘ sách phép DW (15:0..15:18, 15:28) — nhặt được skill nào chưa có là giữ & học ngay!
        // Lưu ý: Flame (15:4, Skill 5) không bán trong shop mà rớt ngoài bãi.
        if (sub == 0 || [nm containsString:@"poison"] || [nm containsString:@"độc"]) { skId = 1; reqEne = 40; }
        else if (sub == 1 || [nm containsString:@"meteorite"] || [nm containsString:@"thiên thạch"]) { skId = 2; reqEne = 104; }
        else if (sub == 2 || ([nm containsString:@"lightning"] && ![nm containsString:@"chain"] && ![nm containsString:@"shock"]) || [nm containsString:@"sét"]) { skId = 3; reqEne = 72; }
        else if (sub == 3 || [nm containsString:@"fire ball"] || [nm containsString:@"fireball"] || [nm containsString:@"cầu lửa"]) { skId = 4; reqEne = 40; }
        else if (sub == 4 || ([nm containsString:@"flame"] && ![nm containsString:@"strike"]) || [nm containsString:@"ngọn lửa"] || [nm containsString:@"cột lửa"]) { skId = 5; reqEne = 160; }
        else if (sub == 5 || ([nm containsString:@"teleport"] && ![nm containsString:@"ally"]) || [nm containsString:@"dịch chuyển"]) { skId = 6; reqEne = 88; }
        else if (sub == 6 || ([nm containsString:@"ice"] && ![nm containsString:@"storm"] && ![nm containsString:@"arrow"]) || [nm containsString:@"đóng băng"]) { skId = 7; reqEne = 120; }
        else if (sub == 7 || [nm containsString:@"twister"] || [nm containsString:@"lốc xoáy"]) { skId = 8; reqEne = 136; }
        else if (sub == 8 || [nm containsString:@"evil spirit"] || [nm containsString:@"quỷ hồn"] || [nm containsString:@"triệu hồn"]) { skId = 9; reqEne = 220; }
        else if (sub == 9 || [nm containsString:@"hellfire"] || [nm containsString:@"hell fire"] || [nm containsString:@"lửa địa ngục"]) { skId = 10; reqEne = 260; }
        else if (sub == 10 || [nm containsString:@"power wave"] || [nm containsString:@"sóng năng lượng"]) { skId = 11; reqEne = 56; }
        else if (sub == 11 || [nm containsString:@"aqua beam"] || [nm containsString:@"cột nước"]) { skId = 12; reqEne = 345; }
        else if (sub == 12 || [nm containsString:@"cometfall"] || [nm containsString:@"comet fall"] || [nm containsString:@"sao băng"]) { skId = 13; reqEne = 320; }
        else if (sub == 13 || [nm containsString:@"inferno"] || [nm containsString:@"vòng lửa"]) { skId = 14; reqEne = 370; }
        else if (sub == 14 || [nm containsString:@"teleport ally"]) { skId = 15; reqEne = 420; }
        else if (sub == 15 || [nm containsString:@"soul barrier"] || [nm containsString:@"mana shield"] || [nm containsString:@"vòng tròn năng lượng"]) { skId = 16; reqEne = 126; }
        else if (sub == 16 || [nm containsString:@"decay"] || [nm containsString:@"độc tố"]) { skId = 38; reqEne = 445; reqC2 = true; }
        else if (sub == 17 || [nm containsString:@"ice storm"] || [nm containsString:@"mưa băng tuyết"]) { skId = 39; reqEne = 435; reqC2 = true; }
        else if (sub == 18 || [nm containsString:@"nova"] || [nm containsString:@"bùng nổ"]) { skId = 40; reqEne = 458; reqC2 = true; }
        else if (sub == 28 || [nm containsString:@"wizardry"] || [nm containsString:@"magic power"]) { skId = 233; reqEne = 220; reqC2 = true; }
    } else if (cls == ROLHeroClass::MG) {
        // Combat STR-MG targeting Fire Slash (55) + Twisting Slash (41) + Impale (47) + Flame Strike (236)
        if (cat == 12) {
            if (sub == 16 || [nm containsString:@"fire slash"] || [nm containsString:@"chém lửa"]) { skId = 55; reqLvl = 100; }
            else if (sub == 7 || [nm containsString:@"twisting"] || [nm containsString:@"xoay kiếm"]) { skId = 41; reqLvl = 80; }
            else if (sub == 13 || [nm containsString:@"impale"] || [nm containsString:@"đâm gió"]) { skId = 47; reqLvl = 28; }
            else if (sub == 46 || sub == 47 || [nm containsString:@"flame strike"]) { skId = 236; reqLvl = 220; }
        }
    } else if (cls == ROLHeroClass::DL) {
        if (cat == 12) {
            if (sub == 21 || [nm containsString:@"fireburst"] || [nm containsString:@"fire burst"]) { skId = 61; reqLvl = 74; }
            else if (sub == 23 || [nm containsString:@"critical damage"]) { skId = 64; reqLvl = 82; }
            else if (sub == 35 || [nm containsString:@"fire scream"]) { skId = 78; reqLvl = 102; }
            else if (sub == 24 || [nm containsString:@"electric spark"]) { skId = 65; reqLvl = 92; }
        }
    } else if (cls == ROLHeroClass::SUM && cat == 15) {
        if (sub == 20 || [nm containsString:@"drain life"]) { skId = 214; reqEne = 50; }
        else if (sub == 19 || [nm containsString:@"chain lightning"]) { skId = 215; reqEne = 92; }
        else if (sub == 21 || [nm containsString:@"lightning shock"]) { skId = 230; reqEne = 152; }
        else if (sub == 23 || [nm containsString:@"berserker"]) { skId = 218; reqEne = 120; }
        else if (sub == 22 || [nm containsString:@"reflection"]) { skId = 217; reqEne = 100; }
    } else if (cat == 12) {
        // Fallback to existing DK / ELF orb table
        return resolveHeroClassOrbInfo(cat, sub, itemName, cfg, heroEne, outSkillId, outReqLvl, outReqEne, outReqClass2);
    }

    if (skId <= 0) return false;
    if (outSkillId) *outSkillId = skId;
    if (outReqLvl) *outReqLvl = reqLvl;
    if (outReqEne) *outReqEne = reqEne;
    if (outReqClass2) *outReqClass2 = reqC2;
    return true;
}

static bool rolIsUnlearnedSkillItemWanted(void *bootstrap, void *login, int cat, int sub, NSString *itemName,
                                          ROLSettings *cfg, int selfBagSlot, int *outSkillId) {
    if (outSkillId) *outSkillId = -1;
    if (cat != 12 && cat != 15) return false;
    if (!bootstrap) bootstrap = g_bootstrapInstance;
    if (!login && bootstrap) login = getLoginClient(bootstrap);
    if (!login) login = s_currentLoginClient ? s_currentLoginClient : g_loginClient;
    if (!cfg) cfg = [ROLSettings shared];

    int heroEne = 0;
    if (login && (uintptr_t)login > 0x100000000) {
        heroEne = (g_offset_login_ene > 0) ? *(int32_t *)((uintptr_t)login + g_offset_login_ene) : *(int32_t *)((uintptr_t)login + 0x4e0);
    }
    int skId = -1, reqLvl = 0, reqEne = 0;
    bool reqC2 = false;
    if (!rolResolveClassSkillItemInfo(cat, sub, itemName, cfg, heroEne, &skId, &reqLvl, &reqEne, &reqC2)) {
        return false;
    }
    if (outSkillId) *outSkillId = skId;

    if (bootstrap && GameBootstrap_SkillIndexOf) {
        int ownedIdx = -1;
        try { @try { ownedIdx = GameBootstrap_SkillIndexOf(bootstrap, skId); } @catch (id ex) {} } catch (...) {}
        if (ownedIdx >= 0) return false; // Already learned!
    }

    // Deduplicate in bag: keep at most 1 copy per unlearned skill
    if (login && (uintptr_t)login > 0x100000000 && g_offset_invSlots > 0) {
        void *invSlots = *(void **)((uintptr_t)login + g_offset_invSlots);
        if (invSlots && (uintptr_t)invSlots > 0x100000000) {
            uint32_t numSlots = *(uint32_t *)((uintptr_t)invSlots + 0x18);
            uint32_t maxU = getUnlockedInvSlotLimit(login, numSlots);
            for (uint32_t s = 12; s < maxU; s++) {
                void *bObj = ((void **)((uintptr_t)invSlots + 0x20))[s];
                if (!bObj || (uintptr_t)bObj < 0x100000000) continue;
                int16_t bt = getItemTypeFromByteObj(bObj);
                if (bt < 0) continue;
                int bCat = bt / 512, bSub = bt % 512;
                if (bCat != 12 && bCat != 15) continue;
                int bSk = -1;
                if (rolResolveClassSkillItemInfo(bCat, bSub, nil, cfg, heroEne, &bSk, NULL, NULL, NULL) && bSk == skId) {
                    if (selfBagSlot < 0) return false;
                    return ((int)s == selfBagSlot);
                }
            }
        }
    }
    return true;
}

// ==============================================================================
// MULTI-CLASS MU HELPER MAIN SKILL SELECTOR
// ==============================================================================
static int rolSelectHelperMainSkillForClass(void *bootstrap, ROLSettings *cfg) {
    if (!bootstrap || !cfg || !GameBootstrap_SkillIndexOf) return -1;
    void *login = getLoginClient(bootstrap);
    ROLHeroClass cls = rolGetHeroClass(cfg);
    auto knows = [bootstrap](int sk) -> bool {
        if (sk <= 0) return false;
        try { @try { return GameBootstrap_SkillIndexOf(bootstrap, sk) >= 0; } @catch (id ex) {} } catch (...) {}
        return false;
    };

    if (cls == ROLHeroClass::DK) {
        return dkHelperBuildSkill(bootstrap, cfg);
    }

    if (cls == ROLHeroClass::MG) {
        // Combat STR-MG: primary skill = Fire Slash (55). When AG (CurBP) is depleted -> switch to Weapon Skill until AG recovers!
        static bool s_mgAgLow = false;
        int curBp = (login && (uintptr_t)login > 0x100000000 && g_offset_login_curBp > 0) ? *(int32_t *)((uintptr_t)login + g_offset_login_curBp) : 100;
        int maxBp = (login && (uintptr_t)login > 0x100000000 && g_offset_login_maxBp > 0) ? *(int32_t *)((uintptr_t)login + g_offset_login_maxBp) : 0;

        int weaponSk = 0;
        if (login && (uintptr_t)login > 0x100000000 && g_offset_invSlots > 0) {
            ROLHeroState st(login, cfg);
            if (st.items) {
                for (int hand = 0; hand < 2; ++hand) {
                    ROLGearItem w = rolReadPacket(st.items[hand], cls);
                    if (w.skill && knows(w.skillId)) { weaponSk = w.skillId; break; }
                }
            }
        }
        if (!weaponSk) {
            for (int sk : {56, 22, 23, 21, 20, 19}) {
                if (knows(sk)) { weaponSk = sk; break; }
            }
        }

        if (knows(55)) { // Fire Slash learned!
            if (maxBp > 0) {
                int lowThresh = 12;
                int recoverThresh = MAX(28, MIN(50, (maxBp * 45) / 100));
                if (!s_mgAgLow && curBp < lowThresh) {
                    s_mgAgLow = true;
                    ROL_Log(@"[ROL MG Build] ⚡ AG cạn (%d/%d) -> Tạm chuyển sang Skill Vũ Khí (%d) chờ hồi AG!", curBp, maxBp, weaponSk);
                } else if (s_mgAgLow && curBp >= recoverThresh) {
                    s_mgAgLow = false;
                    ROL_Log(@"[ROL MG Build] 🔥 AG đã hồi (%d/%d) -> Quay lại dùng Fire Slash (55)!", curBp, maxBp);
                }
            } else {
                s_mgAgLow = false;
            }
            if (!s_mgAgLow) return 55;
            if (weaponSk > 0) return weaponSk;
            if (knows(41)) return 41;
            return 55;
        }
        if (weaponSk > 0) return weaponSk;
        if (knows(41)) return 41; // Twisting Slash fallback
        if (knows(47)) return 47; // Impale fallback
        return 0;
    }

    if (cls == ROLHeroClass::DW) {
        // DW Build: Meteorite (2) vs Flame (5) — whichever deals higher effective damage!
        // MU Online base power: Flame (5) = 25 base DMG + multi-hit AOE pillar (MP cost ~50), Meteorite (2) = 21 base DMG instant burst (MP cost ~12).
        // When both learned: Flame wins when MaxMP >= 75 and CurMP >= 50 (higher total damage + AOE); Meteorite wins when MP pool is tight!
        int curMp = (login && (uintptr_t)login > 0x100000000 && g_offset_login_curMp > 0) ? *(int32_t *)((uintptr_t)login + g_offset_login_curMp) : 100;
        int maxMp = (login && (uintptr_t)login > 0x100000000 && g_offset_login_maxMp > 0) ? *(int32_t *)((uintptr_t)login + g_offset_login_maxMp) : 100;
        bool hasFlame = knows(5);
        bool hasMeteorite = knows(2);
        if (hasFlame && hasMeteorite) {
            // Flame deals higher base + AOE damage when Mana supports 50 MP casts comfortably; otherwise Meteorite deals higher sustained DPS!
            if (maxMp >= 75 && curMp >= 50) return 5;
            return 2;
        }
        if (hasFlame) return (maxMp >= 55 && curMp >= 50) ? 5 : (knows(4) ? 4 : (knows(17) ? 17 : 5));
        if (hasMeteorite) return 2;
        for (int sk : {8, 3, 11, 4, 1, 17}) { // Twister -> Lightning -> Power Wave -> Fire Ball -> Poison -> Energy Ball
            if (knows(sk)) return sk;
        }
        return 0;
    }

    if (cls == ROLHeroClass::ELF) {
        if (knows(235)) return 235; // Multi-Shot Lv220+
        if (knows(52)) return 52;   // Penetration Lv130+
        if (knows(24)) return 24;   // Triple Shot (Bow/Crossbow Skill)
        return 0;
    }

    if (cls == ROLHeroClass::DL) {
        if (knows(78)) return 78; // Fire Scream
        if (knows(61)) return 61; // Fire Burst
        if (knows(66)) return 66; // Force Wave (Scepter skill)
        if (knows(60)) return 60; // Force
        return 0;
    }

    if (cls == ROLHeroClass::SUM) {
        if (knows(230)) return 230; // Lightning Shock
        if (knows(215)) return 215; // Chain Lightning
        if (knows(214)) return 214; // Drain Life
        return 0;
    }

    return -1;
}

// ==============================================================================
// SMART MANA POTION TIER BY CLASS & LEVEL + STARTER WEAPON CHECK
// ==============================================================================
static inline bool rolHeroHasStarterWeaponEquipped(void *login, ROLSettings *cfg) {
    if ((uintptr_t)login < 0x100000000 || !g_offset_invSlots) return false;
    ROLHeroState st(login, cfg);
    if (!st.items) return false;
    for (int hand = 0; hand < 2; ++hand) {
        int16_t t = ((uintptr_t)st.items[hand] >= 0x100000000) ? getItemTypeFromByteObj(st.items[hand]) : -1;
        if (t >= 0) {
            int c = t / 512;
            if ((c >= 0 && c <= 3) || (c == 4 && !isQuiverItem(t, st.items[hand])) || c == 5) return true;
        }
    }
    return false;
}

// Returns recommended Mana Potion tier: 0 = Small (14:4), 1 = Medium (14:5), 2 = Large (14:6)
// - DW: cần bình to sớm (Lv 1-14 Nhỏ, Lv 15-39 Vừa, Lv 40+ Lớn)
// - SUM: Lv 1-19 Nhỏ, Lv 20-59 Vừa, Lv 60+ Lớn
// - MG / DL: tối đa bình Vừa (Lv 1-49 Nhỏ, Lv 50+ Vừa)
// - DK / ELF: tối đa bình Vừa (Lv 1-59 Nhỏ, Lv 60+ Vừa — không bao giờ mua bình Lớn lãng phí!)
static inline int rolRecommendedMpPotionTier(ROLSettings *cfg) {
    ROLHeroClass cls = rolGetHeroClass(cfg);
    int lv = cfg ? (int)cfg.heroLevel : 1;
    if (cls == ROLHeroClass::DW) {
        if (lv >= 40) return 2; // Large Mana
        if (lv >= 15) return 1; // Medium Mana
        return 0;               // Small Mana
    }
    if (cls == ROLHeroClass::SUM) {
        if (lv >= 60) return 2; // Large Mana
        if (lv >= 20) return 1; // Medium Mana
        return 0;               // Small Mana
    }
    if (cls == ROLHeroClass::MG || cls == ROLHeroClass::DL) {
        if (lv >= 50) return 1; // Max Medium Mana
        return 0;               // Small Mana
    }
    // DK / ELF: max Medium Mana (never Large)
    if (lv >= 60) return 1;     // Max Medium Mana
    return 0;                   // Small Mana
}

// ==============================================================================
// MULTI-CLASS SHOP ENGINE (PASI 254, HANZO 251, HERALD 248, ALEX 230, ELBELAND)
// ==============================================================================
struct ROLClassShopOffer {
    ROLGearItem gear;
    int slot = -1;
    int itemType = -1; // For scrolls (cat 15) / orbs (cat 12)
    int scrollSkillId = -1;
    int scrollReqEne = 0;
    int price = -1;
    int group = -1;    // 0=Weapon, 1=Offhand/Shield, 2..6=Armor(Helm..Boots), 7=Scroll/Orb
};

struct ROLClassShopCatalog {
    ROLClassShopOffer offers[64];
    int count = 0;
    NSTimeInterval lastScan = 0;
    int lastFailGold = -1;
    bool scannedOnce = false;
};

static constexpr int kRolShopSlotCount = 5; // 0=Pasi(254), 1=Hanzo(251), 2=Herald(248), 3=Alex(230), 4=Elbeland(415/416/417)
static ROLClassShopCatalog s_rolClassShops[kRolShopSlotCount];
static bool s_rolClassShopsLoaded = false;
static NSString *s_rolEquippedScanHero = nil;

static inline int rolClassShopIndexForNpc(int npc) {
    if (npc == 254) return 0; // Pasi the Mage (Lorencia 118, 113)
    if (npc == 251) return 1; // Hanzo (Lorencia 114, 141)
    if (npc == 248) return 2; // Herald (Lorencia 183, 137)
    if (npc == 230) return 3; // Alex (Lorencia 63, 131)
    return 4;                 // Elbeland Magic/Gear Shop (415/416/417)
}

static inline int rolNpcIdForClassShopIndex(int idx) {
    static constexpr int kIds[kRolShopSlotCount] = {254, 251, 248, 230, 415};
    return (idx >= 0 && idx < kRolShopSlotCount) ? kIds[idx] : 254;
}

static NSString *rolClassShopCachePath(ROLHeroClass cls) {
    return [getContainerDocumentsPath() stringByAppendingPathComponent:
            [NSString stringWithFormat:@"rol_shop_cache_%@.json", rolHeroClassShortCode(cls)]];
}

static void rolSaveClassShopCache(ROLHeroClass cls) {
    NSMutableArray *arr = [NSMutableArray arrayWithCapacity:kRolShopSlotCount];
    for (int s = 0; s < kRolShopSlotCount; ++s) {
        const ROLClassShopCatalog &c = s_rolClassShops[s];
        NSMutableArray *offs = [NSMutableArray arrayWithCapacity:c.count];
        for (int i = 0; i < c.count; ++i) {
            const ROLClassShopOffer &o = c.offers[i];
            [offs addObject:@{
                @"slot": @(o.slot), @"group": @(o.group), @"itemType": @(o.itemType),
                @"scrollSkillId": @(o.scrollSkillId), @"scrollReqEne": @(o.scrollReqEne), @"price": @(o.price),
                @"type": @(o.gear.type), @"cat": @(o.gear.cat), @"sub": @(o.gear.sub),
                @"str": @(o.gear.str), @"agi": @(o.gear.agi), @"vit": @(o.gear.vit),
                @"ene": @(o.gear.ene), @"cmd": @(o.gear.cmd), @"reqLevel": @(o.gear.reqLevel),
                @"itemLevel": @(o.gear.itemLevel), @"defense": @(o.gear.defense), @"damage": @(o.gear.damage),
                @"magicPower": @(o.gear.magicPower), @"skillId": @(o.gear.skillId),
                @"skill": @(o.gear.skill), @"luck": @(o.gear.luck), @"excellent": @(o.gear.excellent),
                @"ancient": @(o.gear.ancient), @"twoHands": @(o.gear.twoHands), @"eligible": @(o.gear.eligible),
                @"option": @(o.gear.option)
            }];
        }
        [arr addObject:@{ @"scannedOnce": @(c.scannedOnce), @"lastFailGold": @(c.lastFailGold), @"offers": offs }];
    }
    NSData *d = [NSJSONSerialization dataWithJSONObject:@{ @"shops": arr } options:0 error:nil];
    if (d) [d writeToFile:rolClassShopCachePath(cls) atomically:YES];
}

static void rolLoadClassShopCacheIfNeeded(ROLHeroClass cls) {
    static ROLHeroClass s_loadedCls = ROLHeroClass::Unknown;
    if (s_rolClassShopsLoaded && s_loadedCls == cls) return;
    s_rolClassShopsLoaded = true;
    s_loadedCls = cls;
    for (int s = 0; s < kRolShopSlotCount; ++s) s_rolClassShops[s] = {};

    NSData *d = [NSData dataWithContentsOfFile:rolClassShopCachePath(cls)];
    if (!d) return;
    NSDictionary *root = [NSJSONSerialization JSONObjectWithData:d options:0 error:nil];
    NSArray *shops = [root isKindOfClass:[NSDictionary class]] ? root[@"shops"] : nil;
    if (![shops isKindOfClass:[NSArray class]]) return;
    for (int s = 0; s < kRolShopSlotCount && s < (int)shops.count; ++s) {
        NSDictionary *sd = shops[s];
        if (![sd isKindOfClass:[NSDictionary class]]) continue;
        ROLClassShopCatalog &c = s_rolClassShops[s];
        c.scannedOnce = [sd[@"scannedOnce"] boolValue];
        c.lastFailGold = sd[@"lastFailGold"] ? [sd[@"lastFailGold"] intValue] : -1;
        NSArray *offs = sd[@"offers"];
        if ([offs isKindOfClass:[NSArray class]]) {
            for (NSDictionary *od in offs) {
                if (c.count >= 64 || ![od isKindOfClass:[NSDictionary class]]) break;
                ROLClassShopOffer o;
                o.slot = [od[@"slot"] intValue];
                o.group = [od[@"group"] intValue];
                o.itemType = [od[@"itemType"] intValue];
                o.scrollSkillId = [od[@"scrollSkillId"] intValue];
                o.scrollReqEne = [od[@"scrollReqEne"] intValue];
                o.price = [od[@"price"] intValue];
                o.gear.type = [od[@"type"] intValue];
                o.gear.cat = [od[@"cat"] intValue];
                o.gear.sub = [od[@"sub"] intValue];
                o.gear.str = [od[@"str"] intValue];
                o.gear.agi = [od[@"agi"] intValue];
                o.gear.vit = [od[@"vit"] intValue];
                o.gear.ene = [od[@"ene"] intValue];
                o.gear.cmd = [od[@"cmd"] intValue];
                o.gear.reqLevel = [od[@"reqLevel"] intValue];
                o.gear.itemLevel = [od[@"itemLevel"] intValue];
                o.gear.defense = [od[@"defense"] intValue];
                o.gear.damage = [od[@"damage"] intValue];
                o.gear.magicPower = [od[@"magicPower"] intValue];
                o.gear.skillId = [od[@"skillId"] intValue];
                o.gear.skill = [od[@"skill"] boolValue];
                o.gear.luck = [od[@"luck"] boolValue];
                o.gear.excellent = [od[@"excellent"] boolValue];
                o.gear.ancient = [od[@"ancient"] boolValue];
                o.gear.twoHands = [od[@"twoHands"] boolValue];
                o.gear.eligible = [od[@"eligible"] boolValue];
                o.gear.option = [od[@"option"] intValue];
                c.offers[c.count++] = o;
            }
        }
    }
}

static void rolScanEquippedOnLoginAllClasses(void *login, ROLSettings *cfg) {
    if ((uintptr_t)login < 0x100000000 || !cfg) return;
    ROLHeroClass cls = rolGetHeroClass(cfg);
    if (cls == ROLHeroClass::Unknown) return;
    if (cls == ROLHeroClass::DK) {
        scanAndSaveDkEquippedOnLogin(login, cfg);
        rolGetOrRollHeroWeaponPath(cfg);
        return;
    }
    NSString *hero = cfg.characterName ?: @"default";
    if ([s_rolEquippedScanHero isEqualToString:hero]) return;
    ROLHeroState st(login, cfg);
    if (!st.items || (st.str <= 0 && st.agi <= 0 && st.level <= 0)) return;

    s_rolEquippedScanHero = [hero copy];
    rolLoadClassShopCacheIfNeeded(cls);
    int armorCount = 0;
    bool hasWpn = false, hasHighWpn = false;
    for (int s = 0; s <= 6; ++s) {
        ROLGearItem g = rolReadPacket(st.items[s], cls);
        if (s <= 1 && g.isWeapon(cls)) {
            hasWpn = true;
            if (g.excellent || g.ancient || g.itemLevel >= 6) hasHighWpn = true;
        }
        if (s >= 2 && g.isArmor(cls)) armorCount++;
    }
    int expectedArmor = (cls == ROLHeroClass::MG) ? 4 : 5;
    if (hasHighWpn && armorCount >= expectedArmor) {
        bool upd = false;
        for (int i = 0; i < kRolShopSlotCount; ++i) {
            if (!s_rolClassShops[i].scannedOnce) { s_rolClassShops[i].scannedOnce = true; upd = true; }
        }
        if (upd) rolSaveClassShopCache(cls);
    }
    ROL_Log(@"[ROL ClassBuild] ✅ Quét trang bị đăng nhập [%@ - %@] Lv%d Path=%s: Weapon=%d(High=%d), Armor=%d/%d",
            hero, rolHeroClassShortCode(cls), st.level,
            (st.path == ROLWeaponPath::TwoHanded) ? "2H/Xbow" : "1H/Bow",
            (int)hasWpn, (int)hasHighWpn, armorCount, expectedArmor);
}

static bool rolSelectClassShopPlans(void *bootstrap, void *login, ROLSettings *cfg,
                                    const ROLClassShopCatalog &catalog, int (&outSlots)[8]) {
    for (int i = 0; i < 8; ++i) outSlots[i] = -1;
    ROLHeroState st(login, cfg);
    if (!st.items) return false;

    ROLGearItem eqWpn = rolReadPacket(st.items[0], st.cls);
    ROLGearItem eqOff = rolReadPacket(st.items[1], st.cls);
    ROLGearItem eqArm[5];
    for (int p = 0; p < 5; ++p) eqArm[p] = rolReadPacket(st.items[2 + p], st.cls);

    // Best owned across bag too so we don't re-buy something already sitting in bag
    ROLGearItem bestWpn = eqWpn, bestOff = eqOff;
    ROLGearItem bestArm[5];
    for (int p = 0; p < 5; ++p) bestArm[p] = eqArm[p];
    for (uint32_t s = 12; s < st.count; ++s) {
        ROLGearItem b = rolReadPacket(st.items[s], st.cls);
        if (!b.eligible) continue;
        if (b.isWeapon(st.cls) && rolIsBetterWeapon(b, bestWpn, st.cls, st.path)) bestWpn = b;
        if (b.isOffhand(st.cls) && rolScoreOffhand(b, st.cls) > rolScoreOffhand(bestOff, st.cls)) bestOff = b;
        if (b.isArmor(st.cls)) {
            int p = b.cat - 7;
            if (p >= 0 && p < 5 && rolIsBetterArmor(b, bestArm[p], st.cls)) bestArm[p] = b;
        }
    }

    int chosenScore[8] = {-1,-1,-1,-1,-1,-1,-1,-1};
    bool any = false;

    int curWpnScore = bestWpn.isWeapon(st.cls) ? rolScoreWeapon(bestWpn, st.cls, st.path) : 0;
    bool alreadyHasWeapon = bestWpn.isWeapon(st.cls);

    for (int i = 0; i < catalog.count; ++i) {
        const ROLClassShopOffer &o = catalog.offers[i];
        if (o.slot < 0 || o.group < 0 || o.group >= 8) continue;
        if (o.price > 0 && st.gold >= 0 && st.gold < o.price) continue;

        if (o.group == 7) {
            // Skill Scroll / Orb trong Shop (DW: chỉ mua các skill farm chủ lực có bán ở Pasi như Meteorite/FireBall/PowerWave/Lightning/SoulBarrier; Flame rớt ngoài bãi không bán trong shop)
            if (o.itemType < 0) continue;
            int c = o.itemType / 512, sb = o.itemType % 512;
            if (st.cls == ROLHeroClass::DW) {
                if (o.scrollSkillId != 2 && o.scrollSkillId != 4 && o.scrollSkillId != 11 &&
                    o.scrollSkillId != 3 && o.scrollSkillId != 8 && o.scrollSkillId != 16) continue;
            }
            if (!rolIsUnlearnedSkillItemWanted(bootstrap, login, c, sb, nil, cfg, -1, NULL)) continue;
            if (o.scrollReqEne > 0 && st.ene + 15 < o.scrollReqEne) continue;
            int sc = 100;
            if (o.scrollSkillId == 2) sc = 300; // Meteorite ưu tiên mua hàng đầu ở Pasi
            else if (o.scrollSkillId == 4 || o.scrollSkillId == 215 || o.scrollSkillId == 230) sc = 220;
            else if (o.scrollSkillId == 11 || o.scrollSkillId == 3 || o.scrollSkillId == 8 || o.scrollSkillId == 16) sc = 180;
            if (sc > chosenScore[7]) { chosenScore[7] = sc; outSlots[7] = o.slot; any = true; }
            continue;
        }

        if (!st.canEquip(o.gear)) continue;

        if (o.group == 0) {
            if (!rolIsBetterWeapon(o.gear, bestWpn, st.cls, st.path)) continue;
            int sc = rolScoreWeapon(o.gear, st.cls, st.path);
            // NHẢY MỐC XA: nếu đã có vũ khí rồi, KHÔNG mua từng cây tăng nhẹ lắt nhắt trong shop (tránh mua 20 cây liên tiếp);
            // chỉ nâng cấp khi vũ khí mới mạnh hơn rõ rệt (>= +40% điểm hoặc >= +140 điểm)!
            if (alreadyHasWeapon && sc < curWpnScore + MAX(140, (curWpnScore * 40) / 100)) continue;
            if (sc > chosenScore[0]) { chosenScore[0] = sc; outSlots[0] = o.slot; any = true; }
        } else if (o.group == 1) {
            // Only buy Shield/Offhand if using 1H path and main hand isn't 2H
            if (st.path == ROLWeaponPath::TwoHanded) continue;
            if (bestWpn.isWeapon(st.cls) && bestWpn.twoHands) continue;
            int curOffSc = rolScoreOffhand(bestOff, st.cls);
            int sc = rolScoreOffhand(o.gear, st.cls);
            if (sc <= curOffSc) continue;
            if (bestOff.isOffhand(st.cls) && sc < curOffSc + 80) continue;
            if (sc > chosenScore[1]) { chosenScore[1] = sc; outSlots[1] = o.slot; any = true; }
        } else if (o.group >= 2 && o.group <= 6) {
            int p = o.group - 2;
            if (st.cls == ROLHeroClass::MG && p == 0) continue; // MG has no Helm!
            if (!rolIsBetterArmor(o.gear, bestArm[p], st.cls)) continue;
            int curArmSc = bestArm[p].isArmor(st.cls) ? rolScoreArmor(bestArm[p], st.cls) : 0;
            int sc = rolScoreArmor(o.gear, st.cls);
            // Nếu ô giáp đó đã có đồ, chỉ nâng khi nhảy bậc giáp rõ rệt (>= +70 điểm)
            if (bestArm[p].isArmor(st.cls) && sc < curArmSc + 70) continue;
            if (sc > chosenScore[o.group]) { chosenScore[o.group] = sc; outSlots[o.group] = o.slot; any = true; }
        }
    }
    return any;
}

static bool rolIsMultiClassShopEngineActive(ROLSettings *cfg) {
    ROLHeroClass cls = rolGetHeroClass(cfg);
    return cfg && cfg.autoBuyShopGearEnabled &&
           (cls == ROLHeroClass::DW || cls == ROLHeroClass::MG || cls == ROLHeroClass::DL || cls == ROLHeroClass::SUM);
}

static int rolPickClassShopNpc(void *bootstrap, void *login, ROLSettings *cfg, int curMap, NSTimeInterval now, int *outTargetMap) {
    if (outTargetMap) *outTargetMap = 0;
    if (!rolIsMultiClassShopEngineActive(cfg) || (uintptr_t)login < 0x100000000) return -1;
    ROLHeroState st(login, cfg);
    // Lv 1 chưa có tiền -> đi đánh quái nhỏ tích Zen trước, không chạy về shop khi mới có vài trăm Zen!
    if (!st.items || st.gold < (curMap == 0 || curMap == 51 ? 6000 : 18000)) return -1;
    rolLoadClassShopCacheIfNeeded(st.cls);

    // Determine relevant NPCs per class
    int npcOrder[4] = {-1, -1, -1, -1};
    int npcCount = 0;
    if (st.cls == ROLHeroClass::DW) {
        npcOrder[npcCount++] = 254; // Pasi the Mage (Staffs, Scrolls, Pad/Bone/Sphinx)
        if (st.path == ROLWeaponPath::OneHanded) npcOrder[npcCount++] = 251; // Hanzo (Shields if needed)
    } else if (st.cls == ROLHeroClass::MG) {
        npcOrder[npcCount++] = 251; // Hanzo (1H/2H Swords)
        npcOrder[npcCount++] = 248; // Herald (Armor)
        npcOrder[npcCount++] = 230; // Alex (Higher weapons/armor)
    } else if (st.cls == ROLHeroClass::DL) {
        npcOrder[npcCount++] = 251; // Hanzo (Scepters/Shields)
        npcOrder[npcCount++] = 248; // Herald (Armor)
        npcOrder[npcCount++] = 230; // Alex
    } else if (st.cls == ROLHeroClass::SUM) {
        if (curMap == 51) npcOrder[npcCount++] = 415; // Elbeland Magic/Gear Shop
        npcOrder[npcCount++] = 254; // Pasi Lorencia fallback
    }

    bool hasWpn = rolHeroHasStarterWeaponEquipped(login, cfg);
    for (int i = 0; i < npcCount; ++i) {
        int npc = npcOrder[i];
        int sIdx = rolClassShopIndexForNpc(npc);
        const ROLClassShopCatalog &cat = s_rolClassShops[sIdx];
        int targetMap = (npc == 415) ? 51 : 0;

        if (!cat.scannedOnce) {
            if (curMap != targetMap && hasWpn && st.level > 25) continue;
            if (cat.lastScan > 0 && now - cat.lastScan < 180.0) continue;
            if (npc == 230 && (!hasWpn || st.level < 18 || st.gold < 45000)) continue;
            if (npc == 248 && st.gold < 35000) continue;
            int minFirstGold = (curMap == targetMap) ? (hasWpn ? 25000 : 8000) : 25000;
            if (st.gold < minFirstGold) continue;
            if (outTargetMap) *outTargetMap = targetMap;
            return npc;
        }

        int planned[8];
        if (!rolSelectClassShopPlans(bootstrap, login, cfg, cat, planned)) continue;

        // Yêu cầu tích đủ mốc Zen lớn trước khi quay về Shop (nhảy mốc xa, mua gom 1 lượt thay vì chạy về nhiều lần!)
        bool hasWpnPlan = (planned[0] >= 0);
        bool hasScrollPlan = (planned[7] >= 0);
        int armorPlanCnt = 0;
        for (int g = 1; g <= 6; ++g) if (planned[g] >= 0) armorPlanCnt++;

        int minTripGold = 8000;
        if (!hasWpn) {
            minTripGold = (curMap == targetMap ? 8000 : 18000);
        } else if (hasWpnPlan) {
            minTripGold = (st.level < 45) ? 35000 : 95000;
        } else if (hasScrollPlan) {
            minTripGold = (curMap == targetMap ? 18000 : 30000);
        } else {
            // Chỉ nâng giáp/khiên: gom mua >= 2 món 1 lượt và có >= 35k Zen!
            if (armorPlanCnt < 2 && st.gold < 65000) continue;
            minTripGold = (curMap == targetMap ? 35000 : 50000);
        }
        if (st.gold < minTripGold) continue;

        if (cat.lastFailGold >= 0 && st.gold <= cat.lastFailGold) continue;
        NSTimeInterval cd = (curMap == targetMap ? 300.0 : 480.0);
        if (cat.lastScan > 0 && now - cat.lastScan < cd) continue;
        if (outTargetMap) *outTargetMap = targetMap;
        return npc;
    }
    return -1;
}

static void rolReadClassShopCatalog(void *bootstrap, void *login, ROLSettings *cfg, int npc,
                                    void **items, uint32_t count, int (&outSlots)[8]) {
    for (int i = 0; i < 8; ++i) outSlots[i] = -1;
    ROLHeroState st(login, cfg);
    if (!st.items) return;
    rolLoadClassShopCacheIfNeeded(st.cls);

    int sIdx = rolClassShopIndexForNpc(npc);
    ROLClassShopCatalog &cat = s_rolClassShops[sIdx];
    cat.count = 0;
    cat.scannedOnce = true;

    for (uint32_t slot = 0; slot < count && cat.count < 64; ++slot) {
        void *mu = items[slot];
        if (!isValidMuItemObject(mu)) continue;
        int16_t type = *(int16_t *)((uintptr_t)mu + 0x10);
        if (type < 0) continue;
        int c = type / 512, sb = type % 512;

        // Check Skill Scrolls / Orbs (cat 12 / 15)
        if (c == 12 || c == 15) {
            int skId = -1, rLvl = 0, rEne = 0;
            bool rC2 = false;
            NSString *nm = getItemDisplayName(mu);
            if (rolResolveClassSkillItemInfo(c, sb, nm, cfg, st.ene, &skId, &rLvl, &rEne, &rC2)) {
                ROLClassShopOffer o;
                o.slot = (int)slot;
                o.group = 7;
                o.itemType = type;
                o.scrollSkillId = skId;
                o.scrollReqEne = rEne;
                o.price = s_dkBuyPrice.read(mu, -1);
                cat.offers[cat.count++] = o;
            }
            continue;
        }

        // Check Class Gear (Weapons, Shields/Offhands, Armor)
        ROLGearItem g = rolReadMuItem(mu, st.cls);
        if (!g.eligible) continue;
        int grp = -1;
        if (g.isWeapon(st.cls)) grp = 0;
        else if (g.isOffhand(st.cls)) grp = 1;
        else if (g.isArmor(st.cls)) grp = 2 + (g.cat - 7);
        if (grp < 0 || grp >= 7) continue;

        ROLClassShopOffer o;
        o.gear = g;
        o.slot = (int)slot;
        o.itemType = type;
        o.price = g.price;
        o.group = grp;
        cat.offers[cat.count++] = o;
    }

    rolSelectClassShopPlans(bootstrap, login, cfg, cat, outSlots);
    rolSaveClassShopCache(st.cls);
    ROL_Log(@"[ROL ClassShop] Scanned NPC %d (%@): %d offers cached (gold=%d, STR=%d, AGI=%d, ENE=%d)",
            npc, rolHeroClassShortCode(st.cls), cat.count, st.gold, st.str, st.agi, st.ene);
}

static void rolMarkClassShopVisit(ROLSettings *cfg, int npc, NSTimeInterval now) {
    ROLHeroClass cls = rolGetHeroClass(cfg);
    rolLoadClassShopCacheIfNeeded(cls);
    s_rolClassShops[rolClassShopIndexForNpc(npc)].lastScan = now;
}

static void rolMarkClassShopBuyFailed(ROLSettings *cfg, int npc, int gold) {
    ROLHeroClass cls = rolGetHeroClass(cfg);
    rolLoadClassShopCacheIfNeeded(cls);
    s_rolClassShops[rolClassShopIndexForNpc(npc)].lastFailGold = gold;
    rolSaveClassShopCache(cls);
}

// ==============================================================================
// MULTI-CLASS AUTO EQUIP (DW / MG / DL / SUM + DK SMART SPEAR/WEAPON SWITCH)
// ==============================================================================
static bool rolEquipMultiClassGear(void *self, void *login, ROLSettings *cfg, NSTimeInterval now, bool unsafeSwap) {
    ROLHeroState st(login, cfg);
    if (!st.items || st.cls == ROLHeroClass::Unknown || st.cls == ROLHeroClass::ELF) return false;
    if (st.cls == ROLHeroClass::DK) {
        // Smart DK combo swap: if Uniria+Impale beats walking WeaponSkill+Satan (or vice versa), swap the winning weapon in!
        if (!unsafeSwap) {
            ROLDkCombatChoice combo = rolEvaluateDkCombatCombo(self, login, cfg);
            if (combo.desiredWeaponSlot >= 12) {
                static NSTimeInterval s_lastSmartDkSwap = 0;
                if (now - s_lastSmartDkSwap >= 3.5) {
                    DkGear cur0 = readDkGearPacket(st.items[0]);
                    DkGear want = readDkGearPacket(st.items[combo.desiredWeaponSlot]);
                    if (want.mainWeapon() && cur0.type != want.type) {
                        DkGear cur1 = readDkGearPacket(st.items[1]);
                        if (want.twoHands && cur1.type >= 0) {
                            int e1 = findDkEmptyBagSlotForItem(login, cur1);
                            if (e1 >= 12) {
                                s_lastSmartDkSwap = now;
                                MuLoginClient_SendItemMove(login, 1, e1);
                                invalidateOwnedSkillScan();
                                return true;
                            }
                        } else if (cur0.type >= 0) {
                            int e0 = findDkEmptyBagSlotForItem(login, cur0);
                            if (e0 >= 12) {
                                s_lastSmartDkSwap = now;
                                ROL_Log(@"[ROL DK SmartCombat] 🔄 Tháo vũ khí slot 0 (type=%d) -> ô %d để đổi sang %s (slot %d)",
                                        cur0.type, e0, combo.useImpaleUniria ? "Spear+Impale+Uniria" : "WeaponSkill+Satan", combo.desiredWeaponSlot);
                                MuLoginClient_SendItemMove(login, 0, e0);
                                invalidateOwnedSkillScan();
                                return true;
                            }
                        } else {
                            s_lastSmartDkSwap = now;
                            ROL_Log(@"[ROL DK SmartCombat] ⚔️ Trang bị vũ khí tối ưu từ ô %d -> Slot 0 (%s)!",
                                    combo.desiredWeaponSlot, combo.useImpaleUniria ? "Spear+Impale+Uniria" : "WeaponSkill+Satan");
                            MuLoginClient_SendItemMove(login, combo.desiredWeaponSlot, 0);
                            invalidateOwnedSkillScan();
                            return true;
                        }
                    }
                }
            }
        }
        return false; // Normal DK equip continues via equipDkBuildGear
    }

    if (unsafeSwap) return false;
    static NSTimeInterval s_lastMultiEquipAt = 0;
    if (now - s_lastMultiEquipAt < 1.6) return false;

    ROLGearItem eq0 = rolReadPacket(st.items[0], st.cls);
    ROLGearItem eq1 = rolReadPacket(st.items[1], st.cls);
    ROLGearItem eqArm[5];
    for (int p = 0; p < 5; ++p) eqArm[p] = rolReadPacket(st.items[2 + p], st.cls);

    int bestWpnSlot = -1, bestOffSlot = -1, bestArmSlot[5] = {-1,-1,-1,-1,-1};
    ROLGearItem bestWpn = eq0, bestOff = eq1;
    ROLGearItem bestArm[5];
    for (int p = 0; p < 5; ++p) bestArm[p] = eqArm[p];

    for (uint32_t s = 12; s < st.count; ++s) {
        ROLGearItem g = rolReadPacket(st.items[s], st.cls);
        if (!st.canEquip(g)) continue;
        if (g.isWeapon(st.cls) && rolIsBetterWeapon(g, bestWpn, st.cls, st.path)) {
            bestWpn = g; bestWpnSlot = (int)s;
        } else if (g.isOffhand(st.cls) && !eq0.twoHands &&
                   (st.path == ROLWeaponPath::OneHanded || st.cls == ROLHeroClass::SUM || st.cls == ROLHeroClass::DL)) {
            if (rolScoreOffhand(g, st.cls) > rolScoreOffhand(bestOff, st.cls)) {
                bestOff = g; bestOffSlot = (int)s;
            }
        } else if (g.isArmor(st.cls)) {
            int p = g.cat - 7;
            if (p >= 0 && p < 5 && rolIsBetterArmor(g, bestArm[p], st.cls)) {
                bestArm[p] = g; bestArmSlot[p] = (int)s;
            }
        }
    }

    auto swapIntoSlot = [&](int bagSlot, int equipSlot, bool clearOffhand) -> bool {
        if (clearOffhand && eq1.type >= 0) {
            int empty1 = findFirstEmptyBagSlotForGear(login, 0);
            if (empty1 >= 12) {
                s_lastMultiEquipAt = now;
                MuLoginClient_SendItemMove(login, 1, empty1);
                invalidateOwnedSkillScan();
                return true;
            }
            return false;
        }
        void *curObj = st.items[equipSlot];
        if ((uintptr_t)curObj >= 0x100000000 && getItemTypeFromByteObj(curObj) >= 0) {
            int empty = (equipSlot == 0) ? findFirstEmpty2x4BagSlot(login, 0) : findFirstEmptyBagSlotForGear(login, 0);
            if (empty < 12) empty = findFirstEmptyBagSlotForGear(login, 0);
            if (empty >= 12) {
                s_lastMultiEquipAt = now;
                MuLoginClient_SendItemMove(login, equipSlot, empty);
                invalidateOwnedSkillScan();
                return true;
            }
            return false;
        }
        s_lastMultiEquipAt = now;
        ROL_Log(@"[ROL ClassEquip] ✨ [%@] Trang bị ô %d -> Slot %d!", rolHeroClassShortCode(st.cls), bagSlot, equipSlot);
        MuLoginClient_SendItemMove(login, bagSlot, equipSlot);
        invalidateOwnedSkillScan();
        return true;
    };

    if (bestWpnSlot >= 12) return swapIntoSlot(bestWpnSlot, 0, bestWpn.twoHands);
    if (bestOffSlot >= 12) return swapIntoSlot(bestOffSlot, 1, false);
    for (int p = 0; p < 5; ++p) {
        if (bestArmSlot[p] >= 12) return swapIntoSlot(bestArmSlot[p], 2 + p, false);
    }
    return false;
}

// ==============================================================================
// MULTI-CLASS SMART STAT ALLOCATION (READS REAL MuItem REQS FOR BAG/SHOP GEAR)
// ==============================================================================
static int rolGetSmartStatForClass(void *login, ROLSettings *cfg) {
    ROLHeroState st(login, cfg);
    if (!st.items || st.cls == ROLHeroClass::Unknown) return -1;
    if (st.cls == ROLHeroClass::DK) return getDkBuildStat(login, cfg);

    int userChosen = (cfg && cfg.selectedStatType >= 0 && cfg.selectedStatType <= 4) ? (int)cfg.selectedStatType : -1;

    // 1. Check real requirements of any better class gear currently sitting in bag!
    ROLGearItem eq0 = rolReadPacket(st.items[0], st.cls);
    ROLGearItem bestTarget;
    int bestMissing = 999999;
    bool foundTarget = false;
    for (uint32_t s = 12; s < st.count; ++s) {
        ROLGearItem g = rolReadPacket(st.items[s], st.cls);
        if (!st.canPlan(g)) continue;
        int miss = st.missingPoints(g);
        if (miss <= 0 || miss > 180) continue;
        bool wanted = false;
        if (g.isWeapon(st.cls) && rolIsBetterWeapon(g, eq0, st.cls, st.path)) wanted = true;
        else if (g.isArmor(st.cls)) {
            int p = g.cat - 7;
            if (p >= 0 && p < 5 && rolIsBetterArmor(g, rolReadPacket(st.items[2 + p], st.cls), st.cls)) wanted = true;
        }
        if (wanted && miss < bestMissing) {
            bestMissing = miss;
            bestTarget = g;
            foundTarget = true;
        }
    }
    if (foundTarget) {
        if (st.str < bestTarget.str) return 0;
        if (st.agi < bestTarget.agi) return 1;
        if ((st.cls == ROLHeroClass::DW || st.cls == ROLHeroClass::SUM || st.cls == ROLHeroClass::DL || st.cls == ROLHeroClass::MG) &&
            st.ene < bestTarget.ene) return 3;
        if (st.cls == ROLHeroClass::DL && st.cmd < bestTarget.cmd) return 4;
    }

    // 2. Class-specific progression curves (when no immediate bag item is waiting for stats)
    if (st.cls == ROLHeroClass::DW) {
        // STR/AGI just enough for Staff/Shield/Armor (Pad/Bone/Sphinx/Legendary), main stat = ENE for Meteorite/Flame!
        if (st.str < 45) return 0;
        if (st.agi < 35) return 1;
        if (st.ene < 180) return 3; // Unlock Fire Ball, Meteorite (104), Flame (160) fast!
        if (st.str < 75) return 0;
        if (st.agi < 65) return 1;
        return (userChosen >= 0) ? userChosen : 3; // ENE default
    }

    if (st.cls == ROLHeroClass::MG) {
        // Combat STR-MG targeting Fire Slash (55): STR/AGI focus (2:1 ratio), enough ENE/AGI for swords & armor
        if (st.str < 120) return 0;
        if (st.agi < 65) return 1;
        if (st.str < 260) return (st.agi * 2 < st.str) ? 1 : 0;
        return (userChosen >= 0) ? userChosen : 0; // STR default
    }

    if (st.cls == ROLHeroClass::DL) {
        if (st.str < 80) return 0;
        if (st.agi < 45) return 1;
        if (st.ene < 120) return 3;
        if (st.cmd < 60) return 4;
        return (userChosen >= 0) ? userChosen : 3; // ENE/STR
    }

    if (st.cls == ROLHeroClass::SUM) {
        if (st.str < 45) return 0;
        if (st.agi < 35) return 1;
        if (st.ene < 180) return 3; // Drain Life / Chain Lightning / Lightning Shock
        return (userChosen >= 0) ? userChosen : 3; // ENE default
    }

    return -1; // ELF keeps its dedicated crossbow/bow stat logic
}

// Check if a bag item is a pending upgrade for DW / MG / DL / SUM (fast zero-alloc path, safe in hot bag scans!)
static bool rolKeepMultiClassBagGear(void *login, ROLSettings *cfg, void *packet, int selfBagSlot) {
    (void)selfBagSlot;
    ROLHeroState st(login, cfg);
    if (!st.items || st.cls == ROLHeroClass::Unknown || st.cls == ROLHeroClass::DK || st.cls == ROLHeroClass::ELF) return false;
    ROLGearItem g = rolReadPacketFast(packet, st.cls);
    if (!g.eligible) return false;

    if (g.isWeapon(st.cls)) {
        ROLGearItem eq0 = rolReadPacketFast(st.items[0], st.cls);
        return rolIsBetterWeapon(g, eq0, st.cls, st.path);
    }
    if (g.isOffhand(st.cls) && st.path == ROLWeaponPath::OneHanded) {
        ROLGearItem eq1 = rolReadPacketFast(st.items[1], st.cls);
        return rolScoreOffhand(g, st.cls) > rolScoreOffhand(eq1, st.cls);
    }
    if (g.isArmor(st.cls)) {
        int p = g.cat - 7;
        if (p >= 0 && p < 5) {
            ROLGearItem eq = rolReadPacketFast(st.items[2 + p], st.cls);
            return rolIsBetterArmor(g, eq, st.cls);
        }
    }
    return false;
}

// ==============================================================================
// BRIDGE CALLBACKS USED BY DKFarmerBuild.h & hook_DkHelperDropFilter
// ==============================================================================
static bool rolIsHeroTwoHandedPath(ROLSettings *cfg) {
    return rolGetOrRollHeroWeaponPath(cfg) == ROLWeaponPath::TwoHanded;
}

static bool rolEvaluateDkImpalePreferred(void *self, void *login, ROLSettings *cfg) {
    ROLDkCombatChoice c = rolEvaluateDkCombatCombo(self, login, cfg);
    return c.useImpaleUniria;
}

static bool rolWantsGroundDropForAllClasses(void *self, void *login, ROLSettings *cfg, void *muItem, int type) {
    if (!self || (uintptr_t)login < 0x100000000 || !cfg || !muItem || type < 0) return false;
    int cat = type / 512, sub = type % 512;

    // 1. Unlearned Skill Orbs (cat 12) & Skill Scrolls (cat 15) for ANY class (DW Meteorite/Flame, MG Fire Slash, ELF Penetration/Multi-Shot, DL Fire Burst/Scream, SUM Drain Life/Chain/Shock)
    if (cat == 12 || cat == 15) {
        NSString *nm = getItemDisplayName(muItem);
        if (rolIsUnlearnedSkillItemWanted(self, login, cat, sub, nm, cfg, -1, NULL)) {
            return true;
        }
        return false;
    }

    // 2. Pets (Satan 13:1 & Uniria 13:2 up to 5)
    if (type == 13 * 512 + 1) return true;
    if (type == 13 * 512 + 2) {
        DkInventory inv(login, cfg);
        return inv.items && (countDkBuildBagItem(inv, type) + countDkPShopItem(login, type, false)) < 5;
    }

    // 3. Class-matching upgrades (Weapons, Shields/Offhand Books, Armor) — ZERO MuItem_FromPacket calls on bag slots!
    if (cat <= 11) {
        ROLHeroClass cls = rolGetHeroClass(cfg);
        if (cls == ROLHeroClass::Unknown || !rolIsGearForClass(cls, cat, sub)) return false;
        ROLHeroState st(login, cfg);
        if (!st.items) return false;
        ROLGearItem drop = rolReadMuItem(muItem, cls);
        if (!st.canPlan(drop) || st.missingPoints(drop) > 160) return false;

        if (drop.isWeapon(cls)) {
            ROLGearItem bestW = rolReadPacketFast(st.items[0], cls);
            if (cls == ROLHeroClass::ELF) {
                ROLGearItem eq1 = rolReadPacketFast(st.items[1], cls);
                if (rolIsBetterWeapon(eq1, bestW, cls, st.path)) bestW = eq1;
            }
            for (uint32_t s = 12; s < st.count; ++s) {
                ROLGearItem b = rolReadPacketFast(st.items[s], cls);
                if (b.isWeapon(cls) && rolIsBetterWeapon(b, bestW, cls, st.path)) bestW = b;
            }
            return rolIsBetterWeapon(drop, bestW, cls, st.path);
        }
        if (drop.isOffhand(cls) && st.path == ROLWeaponPath::OneHanded) {
            ROLGearItem bestO = rolReadPacketFast(st.items[1], cls);
            for (uint32_t s = 12; s < st.count; ++s) {
                ROLGearItem b = rolReadPacketFast(st.items[s], cls);
                if (b.isOffhand(cls) && rolScoreOffhand(b, cls) > rolScoreOffhand(bestO, cls)) bestO = b;
            }
            return rolScoreOffhand(drop, cls) > rolScoreOffhand(bestO, cls);
        }
        if (drop.isArmor(cls)) {
            int p = drop.cat - 7;
            if (p >= 0 && p < 5) {
                ROLGearItem bestA = rolReadPacketFast(st.items[2 + p], cls);
                for (uint32_t s = 12; s < st.count; ++s) {
                    ROLGearItem b = rolReadPacketFast(st.items[s], cls);
                    if (b.isArmor(cls) && b.cat == drop.cat && rolIsBetterArmor(b, bestA, cls)) bestA = b;
                }
                return rolIsBetterArmor(drop, bestA, cls);
            }
        }
    }
    return false;
}

