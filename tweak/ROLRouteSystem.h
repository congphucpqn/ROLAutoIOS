#pragma once

// ==============================================================================
// ROLRouteSystem.h
// Hệ thống Lộ Trình Theo Level + Bản Đồ 2D Ghim Điểm Tọa Độ Chuẩn Game (X, Y)
// - Trục X: 0 (Trái / Tây) -> 255 (Phải / Đông)
// - Trục Y: 0 (Dưới / Nam) -> 255 (Trên / Bắc)  [Trùng 100% tọa độ PlayerController]
// - Tự tính cổng Warp gần nhất với các điểm ghim (VD: Devias 4 -> moveIndex 7)
// - Chọn điểm ghim gần nhất khi bắt đầu, tuần tra random chống lặp đường
// ==============================================================================

typedef struct {
    const char *code;
    const char *label;
} ROLRouteClassOption;

static const ROLRouteClassOption kRolRouteClassOptions[] = {
    { "DK",  "DK (Dark Knight / Blade Knight)" },
    { "DW",  "DW (Dark Wizard / Soul Master)" },
    { "ELF", "ELF (Fairy Elf / Muse Elf)" },
    { "MG",  "MG (Magic Gladiator)" },
    { "DL",  "DL (Dark Lord)" },
    { "SUM", "SUM (Summoner)" },
};
static const int kRolRouteClassOptionCount = (int)(sizeof(kRolRouteClassOptions) / sizeof(kRolRouteClassOptions[0]));

static inline NSString *rolDetectHeroClassCode(ROLSettings *cfg) {
    NSString *cls = (s_lastKnownHeroClass.length > 0) ? s_lastKnownHeroClass : (cfg ? cfg.characterClass : nil);
    NSString *low = cls ? [cls lowercaseString] : @"";
    if ([low containsString:@"knight"] || [low containsString:@"chiến binh"] || [low containsString:@"blade"] || [low isEqualToString:@"dk"]) return @"DK";
    if ([low containsString:@"wizard"] || [low containsString:@"soul"] || [low containsString:@"phù thủy"] || [low isEqualToString:@"dw"]) return @"DW";
    if ([low containsString:@"elf"] || [low containsString:@"tiên nữ"] || [low containsString:@"muse"]) return @"ELF";
    if ([low containsString:@"gladiator"] || [low containsString:@"đấu sĩ"] || [low isEqualToString:@"mg"]) return @"MG";
    if ([low containsString:@"lord"] || [low containsString:@"chúa tể"] || [low isEqualToString:@"dl"]) return @"DL";
    if ([low containsString:@"summon"] || [low containsString:@"thuật sĩ"] || [low isEqualToString:@"sum"]) return @"SUM";
    if (cfg && isHeroDarkKnightClass(cfg)) return @"DK";
    if (cfg && isHeroElfClass(cfg)) return @"ELF";
    return nil;
}

static inline NSString *rolRouteClassCodeFromDict(NSDictionary *route) {
    if (![route isKindOfClass:[NSDictionary class]]) return @"DK";
    NSString *c = route[@"class"];
    if ([c isKindOfClass:[NSString class]] && c.length > 0) {
        return [c uppercaseString];
    }
    return @"DK"; // Chuyển mặc định các lộ trình cũ sang class DK
}

static inline BOOL rolIsBuiltinAutoRoute(NSDictionary *route) {
    if (![route isKindOfClass:[NSDictionary class]]) return NO;
    id flag = route[@"is_builtin"];
    if (flag != nil) return [flag boolValue];
    NSString *rid = route[@"id"];
    if ([rid isKindOfClass:[NSString class]] && [rid hasPrefix:@"__builtin_"]) return YES;
    return NO;
}

static void rolSeedDefaultClassRoutesIfNeeded(NSMutableArray<NSDictionary *> *routes);

static void rolMigrateSavedRoutesClassToDK(NSMutableArray<NSDictionary *> *routes) {
    static BOOL s_didMigrateRoutesClassToDK = NO;
    if (![routes isKindOfClass:[NSMutableArray class]]) return;
    ROLSettings *cfgLock = [ROLSettings shared];
    @synchronized(cfgLock) {
        if (!s_didMigrateRoutesClassToDK) {
            s_didMigrateRoutesClassToDK = YES;
            bool changed = false;
            for (NSUInteger i = 0; i < routes.count; i++) {
                NSDictionary *r = routes[i];
                if (![r isKindOfClass:[NSDictionary class]]) continue;
                NSString *cls = r[@"class"];
                bool needCls = (![cls isKindOfClass:[NSString class]] || cls.length == 0);
                bool needFlag = (r[@"is_builtin"] == nil);
                if (needCls || needFlag) {
                    NSMutableDictionary *mut = [r mutableCopy];
                    if (needCls) mut[@"class"] = @"DK";
                    if (needFlag) mut[@"is_builtin"] = @(rolIsBuiltinAutoRoute(r));
                    routes[i] = [mut copy];
                    changed = true;
                }
            }
            if (changed) {
                savePersistentCustomRoutes(routes);
                ROL_Log(@"[ROLAuto Route] 🎭 Đã tự động chuyển các lộ trình hiện có sang class DK & gắn nhãn [Thủ công]!");
            }
        }
    }
    rolSeedDefaultClassRoutesIfNeeded(routes);
}

struct ROLRouteMapOption {
    int mapId;
    const char *name;
    const char *shortName;
    int gateMove = 0;
};

static const ROLRouteMapOption kRolRouteMapOptions[] = {
    {  0, "Lorencia",    "Lorencia" },
    {  3, "Noria",       "Noria" },
    {  2, "Devias",      "Devias" },
    {  1, "Dungeon",     "Dungeon" },
    {  7, "Atlans",      "Atlans" },
    {  7, "Atlans 2",    "Atlans 2", 12 },
    {  7, "Atlans 3",    "Atlans 3", 13 },
    {  4, "Lost Tower",  "Lost Tower" },
    {  4, "Lost Tower 2", "LT 2", 15 },
    {  4, "Lost Tower 3", "LT 3", 16 },
    {  4, "Lost Tower 4", "LT 4", 17 },
    {  4, "Lost Tower 5", "LT 5", 18 },
    {  4, "Lost Tower 6", "LT 6", 19 },
    {  4, "Lost Tower 7", "LT 7", 20 },
    {  8, "Tarkan",      "Tarkan" },
    { 51, "Elbeland",    "Elbeland" },
    { 33, "Aida",        "Aida" },
    { 37, "Kanturu",     "Kanturu" },
    { 10, "Icarus",      "Icarus" },
};
static const int kRolRouteMapOptionCount = (int)(sizeof(kRolRouteMapOptions) / sizeof(kRolRouteMapOptions[0]));

typedef struct {
    int mapId;
    int moveIndex;
    const char *gateName;
    const char *shortTag;
    TileCoord landing;
} ROLRouteWarpGate;

static const ROLRouteWarpGate kRolRouteWarpGates[] = {
    {  0,  2, "Lorencia",     "Lor",  {139, 130} },
    {  3,  3, "Noria",        "Nor",  {175, 105} },
    {  2,  4, "Devias 1",     "D1",   {216,  45} },
    {  2,  5, "Devias 2",     "D2",   { 22,  51} },
    {  2,  6, "Devias 3",     "D3",   {226, 201} },
    {  2,  7, "Devias 4",     "D4",   {105, 175} },
    {  1,  8, "Dungeon 1",    "Dg1",  {108, 247} },
    {  1,  9, "Dungeon 2",    "Dg2",  {233, 126} },
    {  1, 10, "Dungeon 3",    "Dg3",  {  3,  85} },
    {  7, 11, "Atlans 1",     "A1",   { 24,  19} },
    {  7, 12, "Atlans 2",     "A2",   {225,  51} },
    {  7, 13, "Atlans 3",     "A3",   { 64, 164} },
    {  4, 14, "Lost Tower 1", "LT1",  {208,  77} },
    {  4, 15, "Lost Tower 2", "LT2",  {241, 237} },
    {  4, 16, "Lost Tower 3", "LT3",  { 86, 166} },
    {  4, 17, "Lost Tower 4", "LT4",  { 87,  86} },
    {  4, 18, "Lost Tower 5", "LT5",  {130,  53} },
    {  4, 19, "Lost Tower 6", "LT6",  { 52,  53} },
    {  4, 20, "Lost Tower 7", "LT7",  {  8,  85} },
    {  8, 21, "Tarkan 1",     "Tk1",  {195,  62} },
    {  8, 22, "Tarkan 2",     "Tk2",  { 98, 145} },
    { 10, 23, "Icarus",       "Ica",  { 15,  40} },
    { 33, 25, "Aida 1",       "Ai1",  { 82,  12} },
    { 33, 27, "Aida 2",       "Ai2",  {120, 120} },
    { 51, 31, "Elbeland 1",   "El1",  { 52, 225} },
    { 51, 32, "Elbeland 2",   "El2",  { 88, 195} },
    { 51, 43, "Elbeland 3",   "El3",  {178, 244} },
    { 37, 28, "Kanturu 1",    "K1",   {141, 186} },
    { 37, 29, "Kanturu 2",    "K2",   {141, 186} },
    { 37, 45, "Kanturu 3",    "K3",   {141, 186} },
};
static const int kRolRouteWarpGateCount = (int)(sizeof(kRolRouteWarpGates) / sizeof(kRolRouteWarpGates[0]));

static inline NSString *rolRouteMapBaseName(int mapId) {
    for (int i = 0; i < kRolRouteMapOptionCount; i++) {
        if (kRolRouteMapOptions[i].mapId == mapId) {
            return [NSString stringWithUTF8String:kRolRouteMapOptions[i].name];
        }
    }
    return @"Lorencia";
}

static const ROLRouteWarpGate *rolRouteGate(int mapId, int moveIndex) {
    if (mapId == 30) mapId = 51;
    for (const auto &gate : kRolRouteWarpGates) {
        if (gate.mapId == mapId && gate.moveIndex == moveIndex) return &gate;
    }
    return nullptr;
}

static NSString *rolRouteMapDisplayName(int mapId, int moveIndex) {
    const ROLRouteWarpGate *gate = rolRouteGate(mapId, moveIndex);
    return gate ? [NSString stringWithUTF8String:gate->gateName] : rolRouteMapBaseName(mapId);
}

static inline int rolRouteMapIdFromDict(NSDictionary *route) {
    if (![route isKindOfClass:[NSDictionary class]]) return 0;
    if (route[@"map_id"] != nil) {
        int mid = [route[@"map_id"] intValue];
        if (mid == 30) mid = 51; // Elbeland alias
        return mid;
    }
    NSString *mName = route[@"map_name"];
    int mid = getMapIndexFromName(mName);
    return (mid == 30) ? 51 : mid;
}

static int rolRoutePreferredGate(NSDictionary *route) {
    int moveIndex = [route[@"gate_move_index"] intValue];
    return rolRouteGate(rolRouteMapIdFromDict(route), moveIndex) ? moveIndex : 0;
}

static int rolActiveRoutePreferredGate(ROLSettings *cfg, int mapId) {
    @synchronized(cfg) {
        if (cfg.activeSavedRouteId.length == 0) return 0;
        for (NSDictionary *route in cfg.customSavedRoutes) {
            if ([route[@"id"] isEqualToString:cfg.activeSavedRouteId] && rolRouteMapIdFromDict(route) == mapId) {
                return rolRoutePreferredGate(route);
            }
        }
    }
    return 0;
}

static inline void rolGetSafezoneBoundsForMap(int mapId, int *minX, int *maxX, int *minY, int *maxY) {
    *minX = *maxX = *minY = *maxY = -1;
    switch (mapId) {
        case 0:  *minX = 115; *maxX = 151; *minY = 112; *maxY = 145; break; // Lorencia
        case 3:  *minX = 160; *maxX = 200; *minY =  90; *maxY = 130; break; // Noria
        case 2:  *minX = 195; *maxX = 242; *minY =  25; *maxY =  62; break; // Devias
        case 1:  *minX = 100; *maxX = 118; *minY = 240; *maxY = 255; break; // Dungeon 1
        case 7:  *minX =  15; *maxX =  35; *minY =  12; *maxY =  28; break; // Atlans 1
        case 4:  *minX = 200; *maxX = 218; *minY =  70; *maxY =  85; break; // Lost Tower 1
        case 8:  *minX = 179; *maxX = 215; *minY =  45; *maxY =  79; break; // Tarkan 1
        case 51: *minX =  40; *maxX =  65; *minY = 200; *maxY = 245; break; // Elbeland
        default: break;
    }
}

// Tìm cổng Warp gần nhất và điểm ghim gần cổng Warp đó nhất cho 1 danh sách waypoints (NSArray<NSDictionary *>)
static void rolResolveBestWarpForWaypoints(int mapId,
                                           NSArray *waypoints,
                                           int *outMoveIndex,
                                           NSString **outGateName,
                                           TileCoord *outGateLanding,
                                           int *outNearestWpIdx,
                                           TileCoord *outNearestWp,
                                           float *outMinDist,
                                           int preferredGate = 0) {
    if (mapId == 30) mapId = 51;
    int bestMoveIdx = 2;
    NSString *bestGateName = rolRouteMapBaseName(mapId);
    TileCoord bestLanding = { 128, 128 };
    int bestWpIdx = 0;
    TileCoord bestWp = { 128, 128 };
    float bestDist = 1e9f;

    // Default to first gate of mapId
    for (int g = 0; g < kRolRouteWarpGateCount; g++) {
        if (kRolRouteWarpGates[g].mapId == mapId &&
            (preferredGate == 0 || preferredGate == kRolRouteWarpGates[g].moveIndex)) {
            bestMoveIdx = kRolRouteWarpGates[g].moveIndex;
            bestGateName = [NSString stringWithUTF8String:kRolRouteWarpGates[g].gateName];
            bestLanding = kRolRouteWarpGates[g].landing;
            break;
        }
    }

    if ([waypoints isKindOfClass:[NSArray class]] && waypoints.count > 0) {
        // Parse first valid waypoint as fallback
        for (NSUInteger i = 0; i < waypoints.count; i++) {
            id item = waypoints[i];
            TileCoord wp = { 0, 0 };
            if ([item isKindOfClass:[NSDictionary class]]) {
                wp.x = [item[@"x"] intValue];
                wp.y = [item[@"y"] intValue];
            } else if ([item isKindOfClass:[NSValue class]]) {
                [item getValue:&wp];
            }
            if (wp.x > 0 && wp.y > 0) {
                bestWp = wp;
                bestWpIdx = (int)i;
                break;
            }
        }

        for (int g = 0; g < kRolRouteWarpGateCount; g++) {
            if (kRolRouteWarpGates[g].mapId != mapId ||
                (preferredGate != 0 && preferredGate != kRolRouteWarpGates[g].moveIndex)) continue;
            TileCoord gatePt = kRolRouteWarpGates[g].landing;
            for (NSUInteger i = 0; i < waypoints.count; i++) {
                id item = waypoints[i];
                TileCoord wp = { 0, 0 };
                if ([item isKindOfClass:[NSDictionary class]]) {
                    wp.x = [item[@"x"] intValue];
                    wp.y = [item[@"y"] intValue];
                } else if ([item isKindOfClass:[NSValue class]]) {
                    [item getValue:&wp];
                }
                if (wp.x <= 0 || wp.y <= 0) continue;
                float d = hypotf((float)(gatePt.x - wp.x), (float)(gatePt.y - wp.y));
                if (d < bestDist) {
                    bestDist = d;
                    bestMoveIdx = kRolRouteWarpGates[g].moveIndex;
                    bestGateName = [NSString stringWithUTF8String:kRolRouteWarpGates[g].gateName];
                    bestLanding = gatePt;
                    bestWpIdx = (int)i;
                    bestWp = wp;
                }
            }
        }
    }

    if (outMoveIndex) *outMoveIndex = bestMoveIdx;
    if (outGateName) *outGateName = bestGateName;
    if (outGateLanding) *outGateLanding = bestLanding;
    if (outNearestWpIdx) *outNearestWpIdx = bestWpIdx;
    if (outNearestWp) *outNearestWp = bestWp;
    if (outMinDist) *outMinDist = (bestDist < 1e8f) ? bestDist : 0.0f;
}

// Lộ trình thủ công cùng class không được chồng cấp. Lộ trình Auto vẫn là tuyến dự phòng.
static NSDictionary *rolFindConflictingSavedRoute(ROLSettings *cfg,
                                                  NSString *classCode,
                                                  int minLv,
                                                  int maxLv,
                                                  NSString *excludeRouteId) {
    if (!cfg || classCode.length == 0) return nil;
    if (maxLv < minLv) { int tmp = minLv; minLv = maxLv; maxLv = tmp; }
    NSString *normCls = [classCode uppercaseString];
    NSArray<NSDictionary *> *routesSnap = nil;
    @synchronized(cfg) {
        routesSnap = [cfg.customSavedRoutes copy];
    }
    for (NSDictionary *r in routesSnap) {
        if (![r isKindOfClass:[NSDictionary class]]) continue;
        if (rolIsBuiltinAutoRoute(r)) continue;
        NSString *rId = r[@"id"];
        if (excludeRouteId.length > 0 && [rId isKindOfClass:[NSString class]] && [rId isEqualToString:excludeRouteId]) {
            continue;
        }
        if (![rolRouteClassCodeFromDict(r) isEqualToString:normCls]) continue;
        if (r[@"min_level"] == nil || r[@"max_level"] == nil) continue;
        int oMin = [r[@"min_level"] intValue];
        int oMax = [r[@"max_level"] intValue];
        if (oMax < oMin) { int tmp = oMin; oMin = oMax; oMax = tmp; }
        if (!(maxLv < oMin || minLv > oMax)) {
            return r;
        }
    }
    return nil;
}

// Tìm lộ trình đã lưu khớp với Class + Level hiện tại của nhân vật
// Ưu tiên tuyệt đối: [Thủ công] > [Auto], sau đó đến khoảng level hẹp nhất để không bao giờ nhập nhằng!
static NSDictionary *rolFindMatchingSavedRouteForLevel(ROLSettings *cfg, int level) {
    if (!cfg || level < 0) return nil;
    NSArray<NSDictionary *> *routesSnap = nil;
    @synchronized(cfg) {
        if (cfg.customSavedRoutes.count == 0) return nil;
        routesSnap = [cfg.customSavedRoutes copy];
    }
    NSString *heroCls = rolDetectHeroClassCode(cfg);
    if (heroCls.length == 0) return nil; // Chờ nhận diện đúng Class của nhân vật để không chọn nhầm route của class khác!
    NSDictionary *bestRoute = nil;
    BOOL bestIsManual = NO;
    int bestSpan = 999999;
    for (NSDictionary *r in routesSnap) {
        if (![r isKindOfClass:[NSDictionary class]]) continue;
        NSArray *wps = r[@"waypoints"];
        if (![wps isKindOfClass:[NSArray class]] || wps.count == 0) continue;
        if (r[@"min_level"] == nil || r[@"max_level"] == nil) continue;
        NSString *rCls = rolRouteClassCodeFromDict(r);
        if (![rCls isEqualToString:heroCls]) continue;
        int minLv = [r[@"min_level"] intValue];
        int maxLv = [r[@"max_level"] intValue];
        if (maxLv < minLv) { int tmp = minLv; minLv = maxLv; maxLv = tmp; }
        if (level >= minLv && level <= maxLv) {
            BOOL isManual = !rolIsBuiltinAutoRoute(r);
            int span = maxLv - minLv;
            bool better = false;
            if (!bestRoute) better = true;
            else if (isManual && !bestIsManual) better = true;
            else if (isManual == bestIsManual && span < bestSpan) better = true;
            if (better) {
                bestRoute = r;
                bestIsManual = isManual;
                bestSpan = span;
            }
        }
    }
    return bestRoute;
}

// Format tên hiển thị ngắn gọn cho 1 lộ trình (gắn nhãn rõ ràng [Auto] hoặc [Thủ công])
static NSString *rolFormatSavedRouteDisplayTitle(NSDictionary *r) {
    if (![r isKindOfClass:[NSDictionary class]]) return @"Lộ trình";
    int mapId = rolRouteMapIdFromDict(r);
    NSString *rCls = rolRouteClassCodeFromDict(r);
    NSString *modeTag = rolIsBuiltinAutoRoute(r) ? @"Auto" : @"Thủ công";
    NSArray *wps = r[@"waypoints"];
    NSUInteger cnt = [wps isKindOfClass:[NSArray class]] ? wps.count : 0;
    NSString *gateName = nil;
    rolResolveBestWarpForWaypoints(mapId, wps, NULL, &gateName, NULL, NULL, NULL, NULL, rolRoutePreferredGate(r));
    NSString *baseMap = rolRouteMapBaseName(mapId);
    NSString *mapDisp = (gateName && ![gateName isEqualToString:baseMap])
        ? [NSString stringWithFormat:@"%@→%@", baseMap, gateName]
        : baseMap;
    if (r[@"min_level"] != nil && r[@"max_level"] != nil) {
        return [NSString stringWithFormat:@"[%@][%@] Lv %d–%d | %@ (%luđ)",
                rCls, modeTag, [r[@"min_level"] intValue], [r[@"max_level"] intValue], mapDisp, (unsigned long)cnt];
    }
    NSString *name = r[@"name"] ?: mapDisp;
    return [NSString stringWithFormat:@"[%@][%@] %@ [%@] (%luđ)", rCls, modeTag, name, mapDisp, (unsigned long)cnt];
}

// Áp dụng lộ trình đã lưu cho nhân vật (tự chọn cổng warp gần nhất + điểm ghim gần nhất + chạy luôn nếu bot đang bật)
static BOOL rolApplySavedRoute(NSDictionary *route, ROLSettings *cfg, BOOL triggerNavAndWarp) {
    if (![route isKindOfClass:[NSDictionary class]] || !cfg) return NO;
    NSArray *savedWps = route[@"waypoints"];
    if (![savedWps isKindOfClass:[NSArray class]] || savedWps.count == 0) return NO;

    int mapId = rolRouteMapIdFromDict(route);
    int bestMoveIdx = 2;
    NSString *bestGateName = nil;
    TileCoord bestGateLanding = { 128, 128 };
    int bestWpIdx = 0;
    TileCoord bestWp = { 0, 0 };
    float minGateDist = 0.0f;
    rolResolveBestWarpForWaypoints(mapId, savedWps, &bestMoveIdx, &bestGateName, &bestGateLanding, &bestWpIdx, &bestWp,
                                  &minGateDist, rolRoutePreferredGate(route));

    NSMutableArray<NSValue *> *parsedWps = [NSMutableArray array];
    for (id item in savedWps) {
        TileCoord wp = { 0, 0 };
        if ([item isKindOfClass:[NSDictionary class]]) {
            wp.x = [item[@"x"] intValue];
            wp.y = [item[@"y"] intValue];
        } else if ([item isKindOfClass:[NSValue class]]) {
            [item getValue:&wp];
        }
        if (wp.x > 0 && wp.y > 0 && wp.x < 256 && wp.y < 256) {
            [parsedWps addObject:[NSValue valueWithBytes:&wp objCType:@encode(TileCoord)]];
        }
    }
    if (parsedWps.count == 0) return NO;

    // Nếu nhân vật đang ở cùng bản đồ vật lý & ở gần bãi hơn cổng warp thì chọn điểm ghim gần nhân vật nhất;
    // ngược lại chọn điểm ghim gần cổng warp nhất!
    int curMapIdx = g_bootstrapInstance ? getCurrentMapIndex(g_bootstrapInstance) : -1;
    if (curMapIdx == 30) curMapIdx = 51;
    int startIdx = (bestWpIdx >= 0 && bestWpIdx < (int)parsedWps.count) ? bestWpIdx : 0;
    TileCoord startCoord = bestWp;
    if (startCoord.x <= 0 || startCoord.y <= 0) {
        [parsedWps[startIdx] getValue:&startCoord];
    }

    bool needWarpSubzone = false;
    if (curMapIdx == mapId && cfg.currentCoord.x > 0 && cfg.currentCoord.y > 0) {
        float bestHeroDist = 1e9f;
        int bestHeroIdx = startIdx;
        TileCoord bestHeroWp = startCoord;
        for (int i = 0; i < (int)parsedWps.count; i++) {
            TileCoord wp;
            [parsedWps[i] getValue:&wp];
            float dh = hypotf((float)(cfg.currentCoord.x - wp.x), (float)(cfg.currentCoord.y - wp.y));
            if (dh < bestHeroDist) {
                bestHeroDist = dh;
                bestHeroIdx = i;
                bestHeroWp = wp;
            }
        }
        // Nếu đang ở quá xa các điểm ghim (> khoảng cách từ cổng warp + 55 ô) VÀ không đứng gần cổng warp đó (> 35 ô) -> mới warp tới cổng gần nhất!
        float distToGateLanding = (bestGateLanding.x > 0 && bestGateLanding.y > 0)
            ? hypotf((float)(cfg.currentCoord.x - bestGateLanding.x), (float)(cfg.currentCoord.y - bestGateLanding.y))
            : 999.0f;
        if (distToGateLanding > 35.0f && bestHeroDist > minGateDist + 55.0f) {
            needWarpSubzone = true;
        } else {
            startIdx = bestHeroIdx;
            startCoord = bestHeroWp;
        }
    }

    @synchronized(cfg) {
        s_manualMapHoldUntil = 0;
        s_manualMapHoldMapIdx = -1;
        cfg.activeSavedRouteId = route[@"id"] ?: @"";
        cfg.selectedLevelPreset = -1;
        cfg.targetMapName = bestGateName ?: rolRouteMapBaseName(mapId);
        cfg.targetSpot = startCoord;
        cfg.recentMarkedSpot = startCoord;
        cfg.recentMarkedMap = cfg.targetMapName;
        [cfg.customPatrolWaypoints removeAllObjects];
        [cfg.customPatrolWaypoints addObjectsFromArray:parsedWps];
        cfg.combatMode = (parsedWps.count >= 2) ? 2 : 0;
        s_patrolStationIdx = startIdx;
        s_humanActiveTarget = { -1, -1 };
        g_corridorStepIdx = -1;
    }
    [cfg save];

    if (triggerNavAndWarp && cfg.isBotRunning) {
        g_botState = ROLBotStateNavigatingToSpot;
        NSTimeInterval nowApply = [NSDate timeIntervalSinceReferenceDate];
        if (bestMoveIdx > 0 && (curMapIdx != mapId || needWarpSubzone) && (nowApply - s_lastWarpTime >= 6.0)) {
            g_remoteCmdWarpMapId = bestMoveIdx;
            g_remoteCmdWarp = YES;
        }
    }

    ROL_Log(@"[ROLAuto Route] 🗺️ Đã kích hoạt lộ trình [%@] -> Warp ưu tiên: %@ (moveIdx=%d), điểm đầu #%d (%d,%d), tổng %lu điểm.",
            rolFormatSavedRouteDisplayTitle(route), cfg.targetMapName, bestMoveIdx,
            startIdx + 1, startCoord.x, startCoord.y, (unsigned long)parsedWps.count);
    return YES;
}

// ==============================================================================
// BỘ TỌA ĐỘ CHUẨN ĐỊA HÌNH 100% LOS (THAM KHẢO & CHỌN LỌC TỪ BẢN V1.2.8 VERIFIED)
// - Lorencia T1 (Lv 1-7): 16 trạm Đông Lorencia quái dày, cách SafeZone >= 20 ô
// - Lorencia T2 (Lv 8-13): 22 trạm Đông–Nam Bull/Hound, không chạm cổng thành
// - Lorencia Outer (Lv 14-19): 42 trạm Vành đai ngoài Skeleton/Lich/Giant
// - Noria T1 (Lv 1-7): 26 trạm tân thủ rộng (min_wd=4, 100% LOS)
// - Noria T2 (Lv 8-13): 32 trạm phủ 6 phân khu (min_wd=3, 100% LOS)
// - Noria Outer (Lv 14-19): 41 trạm rừng sâu Agon/Stone Golem xa SafeZone
// ==============================================================================
static const TileCoord kRolV3LorT1[16] = {
    {184, 126}, {196, 126}, {206, 118}, {208, 104}, {204, 90},  {194, 80},  {182, 74},  {172, 82},
    {176, 96},  {184, 108}, {192, 118}, {198, 134}, {208, 142}, {208, 130}, {196, 134}, {186, 132}
};
static const TileCoord kRolV3LorT2[22] = {
    {188, 126}, {204, 120}, {212, 104}, {206, 86},  {192, 72},  {174, 62},  {154, 56},  {134, 50},
    {114, 52},  {96, 58},   {84, 72},   {96, 68},   {116, 62},  {136, 60},  {156, 66},  {174, 74},
    {188, 86},  {196, 102}, {200, 118}, {204, 136}, {196, 148}, {188, 138}
};
static const TileCoord kRolV3LorOuter[42] = {
    {192, 140}, {206, 152}, {210, 168}, {196, 174}, {178, 176}, {162, 182}, {152, 196}, {136, 203},
    {118, 203}, {98, 198},  {80, 190},  {64, 182},  {48, 172},  {40, 154},  {40, 134},  {38, 114},
    {42, 92},   {52, 72},   {68, 56},   {88, 48},   {110, 44},  {132, 46},  {154, 50},  {174, 60},
    {192, 72},  {206, 88},  {214, 106}, {212, 124}, {198, 124}, {192, 106}, {182, 88},  {166, 74},
    {148, 66},  {128, 62},  {108, 66},  {90, 78},   {82, 98},   {82, 120},  {84, 144},  {96, 164},
    {118, 176}, {148, 178}
};
static const TileCoord kRolV3NorT1[26] = {
    {160, 148}, {172, 152}, {184, 154}, {196, 154}, {208, 158}, {222, 160}, {234, 166}, {236, 178},
    {232, 190}, {220, 190}, {206, 184}, {192, 182}, {178, 180},
    {166, 174}, {156, 172}, {144, 166}, {132, 160}, {118, 160}, {104, 158}, {88, 144},
    {100, 136}, {114, 136}, {128, 142}, {144, 148}, {152, 156}, {156, 150}
};
static const TileCoord kRolV3NorT2[32] = {
    {160, 148}, {174, 152}, {188, 154}, {204, 158}, {220, 160}, {234, 166}, {236, 180}, {234, 196},
    {226, 210}, {214, 216}, {202, 212}, {200, 198}, {188, 186}, {176, 192}, {168, 206}, {154, 214},
    {138, 208}, {124, 204}, {108, 204}, {92, 202},  {88, 188},  {84, 174},  {84, 160},  {88, 144},
    {100, 136}, {114, 136}, {128, 142}, {144, 148}, {156, 158}, {166, 170}, {172, 164}, {168, 154}
};
static const TileCoord kRolV3NorOuter[41] = {
    {218, 158}, {238, 162}, {238, 184}, {240, 190}, {240, 212}, {238, 222}, {220, 226}, {218, 226},
    {197, 226}, {190, 222}, {187, 223}, {166, 220}, {162, 222}, {141, 224}, {132, 225}, {111, 225},
    {105, 219}, {98, 222},  {76, 222},  {64, 219},  {42, 219},  {32, 220},  {24, 216},  {20, 209},
    {22, 196},  {28, 190},  {28, 168},  {28, 154},  {46, 142},  {50, 138},  {72, 138},  {88, 138},
    {94, 146},  {114, 155}, {124, 156}, {138, 162}, {155, 175}, {160, 180}, {182, 180}, {192, 174},
    {211, 165}
};
static const TileCoord kRolV3ElbT1[10] = {
    {52, 192}, {60, 186}, {68, 180}, {72, 170}, {62, 168},
    {52, 174}, {46, 184}, {58, 196}, {64, 190}, {56, 182}
};
static const TileCoord kRolV3ElbT2[12] = {
    {52, 165}, {62, 155}, {65, 140}, {76, 148}, {72, 168}, {58, 178},
    {44, 156}, {50, 138}, {70, 126}, {86, 136}, {94, 118}, {108, 92}
};
// Devias 4 mở rộng 16 điểm (kết hợp đồi tuyết + thung lũng ELF6/ELF7 để Spot Scout & Lock chọn bãi đông vắng nhất)
static const TileCoord kRolV3Devias4[16] = {
    {65, 186}, {60, 190}, {66, 210}, {66, 224}, {58, 236}, {44, 238},
    {30, 230}, {24, 214}, {36, 195}, {34, 190}, {46, 186}, {60, 192},
    {105, 187}, {115, 163}, {102, 174}, {92, 171}
};

// Trạng thái hạ bậc an toàn khi tử vong liên tiếp >= 2 lần trong 3 phút (tạm lùi xuống bãi dưới 10 phút)
static NSTimeInterval s_routeStepDownUntil = 0;
static int s_routeStepDownMaxLv = 0;

static NSMutableArray<NSDictionary *> *rolBuildWaypointsForV3Spec(int specCode) {
    NSMutableArray *wps = [NSMutableArray array];
    auto addArr = ^(const TileCoord *arr, int cnt) {
        for (int i = 0; i < cnt; i++) {
            [wps addObject:@{ @"x": @(arr[i].x), @"y": @(arr[i].y) }];
        }
    };
    if (specCode == -20) addArr(kRolV3LorT1, 16);
    else if (specCode == -21) addArr(kRolV3LorT2, 22);
    else if (specCode == -22) addArr(kRolV3LorOuter, 42);
    else if (specCode == -23) addArr(kRolV3NorT1, 26);
    else if (specCode == -24) addArr(kRolV3NorT2, 32);
    else if (specCode == -25) addArr(kRolV3NorOuter, 41);
    else if (specCode == -26) addArr(kRolV3ElbT1, 10);
    else if (specCode == -27) addArr(kRolV3ElbT2, 12);
    else if (specCode == -28) addArr(kRolV3Devias4, 16);
    else if (specCode >= 0 && specCode < g_levelPatrolPresetCount) {
        const ROLLevelPatrolPreset &pr = g_levelPatrolPresets[specCode];
        for (int i = 0; i < pr.pointCount; i++) {
            [wps addObject:@{ @"x": @(pr.points[i].x), @"y": @(pr.points[i].y) }];
        }
    }
    return wps;
}

// Tạo lộ trình mặc định tích hợp sẵn V3 theo từng Class + Level (Lv 1 -> 400):
// Dùng các vòng địa hình verified 100% LOS từ bản cũ v1.2.8:
// Lv 1-7 -> Lv 8-13 -> Lv 14-19 -> Lv 20-27 Devias 1 -> Lv 28-39 Devias 2 -> Lv 40-84 Devias 3/4 -> Lv 85-149 Atlans 1 -> Lv 150+ Atlans 2/3 -> Tarkan -> Aida -> Icarus.
static NSDictionary *rolBuildDefaultClassRouteForLevel(ROLSettings *cfg, int level) {
    if (!cfg || level <= 0) return nil;
    NSString *heroCls = rolDetectHeroClassCode(cfg);
    if (heroCls.length == 0) return nil;

    int curMap = g_bootstrapInstance ? getCurrentMapIndex(g_bootstrapInstance) : -1;
    if (curMap == 30) curMap = 51;
    void *login = g_bootstrapInstance ? getLoginClient(g_bootstrapInstance) : NULL;
    int gold = (login && MuLoginClient_get_Gold) ? MuLoginClient_get_Gold(login) : 999999;

    BOOL isElf = [heroCls isEqualToString:@"ELF"];
    BOOL isSum = [heroCls isEqualToString:@"SUM"];
    BOOL isRanged = (isElf || [heroCls isEqualToString:@"DW"] || isSum);

    int mapId = 0;
    NSString *mapName = @"Lorencia";
    NSString *tierTag = @"lor_t1";
    int specCode = -20;

    if (level <= 7) {
        if (isElf) { mapId = 3; mapName = @"Noria"; specCode = -23; tierTag = @"nor_t1"; }
        else if (isSum && (curMap == 51 || gold >= 2000)) { mapId = 51; mapName = @"Elbeland 1"; specCode = -26; tierTag = @"elb_t1"; }
        else { mapId = 0; mapName = @"Lorencia"; specCode = -20; tierTag = @"lor_t1"; }
    } else if (level <= 13) {
        if (isElf) { mapId = 3; mapName = @"Noria"; specCode = -24; tierTag = @"nor_t2"; }
        else if (isSum && (curMap == 51 || gold >= 2000)) { mapId = 51; mapName = @"Elbeland 1"; specCode = -27; tierTag = @"elb_t2"; }
        else { mapId = 0; mapName = @"Lorencia"; specCode = -21; tierTag = @"lor_t2"; }
    } else if (level <= 19) {
        if (isElf) { mapId = 3; mapName = @"Noria"; specCode = -25; tierTag = @"nor_outer"; }
        else { mapId = 0; mapName = @"Lorencia"; specCode = -22; tierTag = @"lor_outer"; }
    } else if (level <= 27) {
        mapId = 2; mapName = @"Devias 1"; specCode = 14; tierTag = @"d1";
    } else if (level <= 39) {
        mapId = 2; mapName = @"Devias 2"; specCode = 15; tierTag = @"d2";
    } else if (level <= 84) {
        mapId = 2;
        if (isRanged) { mapName = @"Devias 4"; specCode = -28; tierTag = @"d4"; }
        else { mapName = @"Devias 3"; specCode = 2; tierTag = @"d3"; }
    } else if (level <= 149) {
        mapId = 7; mapName = @"Atlans 1"; specCode = 4; tierTag = @"atl1";
    } else if (level <= 184) {
        mapId = 7; mapName = @"Atlans 2"; specCode = 7; tierTag = @"atl2";
    } else if (level <= 224) {
        mapId = 7; mapName = @"Atlans 3"; specCode = 9; tierTag = @"atl3";
    } else if (level <= 274) {
        mapId = 8; mapName = @"Tarkan 1"; specCode = 10; tierTag = @"tk1";
    } else if (level <= 319) {
        mapId = 33; mapName = @"Aida"; specCode = 12; tierTag = @"aida";
    } else {
        mapId = 10; mapName = @"Icarus"; specCode = 13; tierTag = @"ica";
    }

    // Nếu thiếu 2,000 Zen để Warp sang map mới -> tạm giữ ở bãi quái dày map hiện tại để farm Zen trước!
    if (curMap >= 0 && curMap != mapId && gold < 2000) {
        if (curMap == 3) { mapId = 3; mapName = @"Noria"; specCode = (level <= 7) ? -23 : ((level <= 13) ? -24 : -25); tierTag = @"zen_nor"; }
        else if (curMap == 51) { mapId = 51; mapName = @"Elbeland 1"; specCode = (level <= 7) ? -26 : -27; tierTag = @"zen_elb"; }
        else { mapId = 0; mapName = @"Lorencia"; specCode = (level <= 7) ? -20 : ((level <= 13) ? -21 : -22); tierTag = @"zen_lor"; }
    }

    NSMutableArray *wps = rolBuildWaypointsForV3Spec(specCode);
    if (wps.count == 0) return nil;

    return @{
        @"id": [NSString stringWithFormat:@"__builtin_%@_%@", heroCls, tierTag],
        @"name": [NSString stringWithFormat:@"Chuẩn %@ (%@)", heroCls, mapName],
        @"class": heroCls,
        @"is_builtin": @YES,
        @"map_id": @(mapId),
        @"map_name": mapName,
        @"waypoints": wps
    };
}

static void rolSortSavedRoutesInPlace(NSMutableArray<NSDictionary *> *routes) {
    [routes sortUsingComparator:^NSComparisonResult(NSDictionary *a, NSDictionary *b) {
        NSString *ca = rolRouteClassCodeFromDict(a);
        NSString *cb = rolRouteClassCodeFromDict(b);
        NSComparisonResult cr = [ca compare:cb];
        if (cr != NSOrderedSame) return cr;
        int la = a[@"min_level"] ? [a[@"min_level"] intValue] : 9999;
        int lb = b[@"min_level"] ? [b[@"min_level"] intValue] : 9999;
        if (la != lb) return (la < lb) ? NSOrderedAscending : NSOrderedDescending;
        int ma = a[@"max_level"] ? [a[@"max_level"] intValue] : 9999;
        int mb = b[@"max_level"] ? [b[@"max_level"] intValue] : 9999;
        return (ma < mb) ? NSOrderedAscending : ((ma > mb) ? NSOrderedDescending : NSOrderedSame);
    }];
}

// Nạp / khôi phục bộ lộ trình [Auto] V3 chuẩn địa hình cho 1 Class cụ thể.
// - replaceManual == NO: chỉ thay thế các lộ trình [Auto] cũ, GIỮ NGUYÊN 100% lộ trình [Thủ công] và tự cắt/tránh trùng level!
// - replaceManual == YES: xóa toàn bộ lộ trình của Class này và khôi phục trọn bộ [Auto] V3 chuẩn.
static int rolSeedBuiltinV3RoutesForClass(NSMutableArray<NSDictionary *> *routes, NSString *clsCode, BOOL replaceManual) {
    if (![routes isKindOfClass:[NSMutableArray class]] || clsCode.length == 0) return 0;

    struct BuiltinBandSpec {
        int minLv;
        int maxLv;
        int mapId;
        const char *mapName;
        const char *tag;
        int specCode;
    };

    for (NSInteger rIdx = (NSInteger)routes.count - 1; rIdx >= 0; rIdx--) {
        NSDictionary *ex = routes[rIdx];
        if (![ex isKindOfClass:[NSDictionary class]]) continue;
        if (![rolRouteClassCodeFromDict(ex) isEqualToString:clsCode]) continue;
        if (replaceManual || rolIsBuiltinAutoRoute(ex)) {
            [routes removeObjectAtIndex:rIdx];
        }
    }

    bool occupied[401];
    memset(occupied, 0, sizeof(occupied));
    for (NSDictionary *ex in routes) {
        if (![ex isKindOfClass:[NSDictionary class]]) continue;
        if (![rolRouteClassCodeFromDict(ex) isEqualToString:clsCode]) continue;
        if (ex[@"min_level"] == nil || ex[@"max_level"] == nil) continue;
        int eMin = MAX(0, MIN(400, [ex[@"min_level"] intValue]));
        int eMax = MAX(0, MIN(400, [ex[@"max_level"] intValue]));
        if (eMax < eMin) { int t = eMin; eMin = eMax; eMax = t; }
        for (int lv = eMin; lv <= eMax; lv++) occupied[lv] = true;
    }

    BOOL isElf = [clsCode isEqualToString:@"ELF"];
    BOOL isSum = [clsCode isEqualToString:@"SUM"];
    BOOL isRanged = (isElf || [clsCode isEqualToString:@"DW"] || isSum);

    BuiltinBandSpec bands[12] = {
        {   1,   7, isElf ? 3 : (isSum ? 51 : 0),
            isElf ? "Noria T1 (Tân thủ)" : (isSum ? "Elbeland 1 (Tân thủ)" : "Lorencia T1 (Đông)"),
            isElf ? "nor_t1" : (isSum ? "elb_t1" : "lor_t1"),
            isElf ? -23 : (isSum ? -26 : -20) },
        {   8,  13, isElf ? 3 : (isSum ? 51 : 0),
            isElf ? "Noria T2 (6 Khu)" : (isSum ? "Elbeland 1 (Giữa)" : "Lorencia T2 (Đông-Nam)"),
            isElf ? "nor_t2" : (isSum ? "elb_t2" : "lor_t2"),
            isElf ? -24 : (isSum ? -27 : -21) },
        {  14,  19, isElf ? 3 : 0,
            isElf ? "Noria Rừng Sâu" : "Lorencia Vành Đai",
            isElf ? "nor_outer" : "lor_outer",
            isElf ? -25 : -22 },
        {  20,  27,  2, "Devias 1", "d1",   14 },
        {  28,  39,  2, "Devias 2", "d2",   15 },
        {  40,  84,  2, isRanged ? "Devias 4" : "Devias 3", isRanged ? "d4" : "d3", isRanged ? -28 : 2 },
        {  85, 149,  7, "Atlans 1", "atl1",  4 },
        { 150, 184,  7, "Atlans 2", "atl2",  7 },
        { 185, 224,  7, "Atlans 3", "atl3",  9 },
        { 225, 274,  8, "Tarkan 1", "tk1",  10 },
        { 275, 319, 33, "Aida",     "aida", 12 },
        { 320, 400, 10, "Icarus",   "ica",  13 },
    };

    int addedCount = 0;
    for (int bi = 0; bi < 12; bi++) {
        const BuiltinBandSpec &b = bands[bi];
        NSMutableArray *wps = rolBuildWaypointsForV3Spec(b.specCode);
        if (wps.count == 0) continue;

        int lv = b.minLv;
        int segIdx = 0;
        while (lv <= b.maxLv) {
            while (lv <= b.maxLv && occupied[lv]) lv++;
            if (lv > b.maxLv) break;
            int segStart = lv;
            while (lv <= b.maxLv && !occupied[lv]) {
                occupied[lv] = true;
                lv++;
            }
            int segEnd = lv - 1;
            NSString *mapName = [NSString stringWithUTF8String:b.mapName];
            NSString *gateName = nil;
            TileCoord bestStart = { 128, 128 };
            rolResolveBestWarpForWaypoints(b.mapId, wps, NULL, &gateName, NULL, NULL, &bestStart, NULL);
            NSString *rId = (segIdx == 0)
                ? [NSString stringWithFormat:@"__builtin_%@_%s", clsCode, b.tag]
                : [NSString stringWithFormat:@"__builtin_%@_%s_%d", clsCode, b.tag, segIdx];
            segIdx++;
            NSDictionary *rDict = @{
                @"id": rId,
                @"class": clsCode,
                @"is_builtin": @YES,
                @"name": [NSString stringWithFormat:@"[%@][Auto] Lv %d-%d | %@", clsCode, segStart, segEnd, mapName],
                @"min_level": @(segStart),
                @"max_level": @(segEnd),
                @"map_id": @(b.mapId),
                @"map_name": gateName ?: mapName,
                @"destination": @{ @"x": @(bestStart.x), @"y": @(bestStart.y) },
                @"waypoints": [wps copy]
            };
            [routes addObject:rDict];
            addedCount++;
        }
    }
    return addedCount;
}

// Nạp sẵn toàn bộ lộ trình chuẩn V3 (tọa độ địa hình verified 100% LOS từ bản cũ v1.2.8 + mốc cấp tối ưu) cho cả 6 Class
static void rolSeedDefaultClassRoutesIfNeeded(NSMutableArray<NSDictionary *> *routes) {
    static BOOL s_didSeedMemoryCheck = NO;
    if (s_didSeedMemoryCheck) return;
    if (![routes isKindOfClass:[NSMutableArray class]]) return;
    ROLSettings *cfgLock = [ROLSettings shared];
    @synchronized(cfgLock) {
        if (s_didSeedMemoryCheck) return;
        s_didSeedMemoryCheck = YES;

        NSUserDefaults *defaults = [NSUserDefaults standardUserDefaults];
        bool anyAdded = false;
        for (int ci = 0; ci < kRolRouteClassOptionCount; ci++) {
            NSString *clsCode = [NSString stringWithUTF8String:kRolRouteClassOptions[ci].code];
            NSString *seedKeyV3 = [NSString stringWithFormat:@"ROL_SeededBuiltinRoutesV3_%@", clsCode];
            if ([defaults boolForKey:seedKeyV3]) continue;

            int added = rolSeedBuiltinV3RoutesForClass(routes, clsCode, NO);
            if (added > 0) anyAdded = true;
            [defaults setBool:YES forKey:seedKeyV3];
        }

        if (anyAdded) {
            rolSortSavedRoutesInPlace(routes);
            [defaults synchronize];
            savePersistentCustomRoutes(routes);
            ROL_Log(@"[ROLAuto Route] 🗺️ Đã nạp bộ lộ trình [Auto] V3 (địa hình verified 100%% LOS) cho 6 Class!");
        }
    }
}

// Khôi phục / cập nhật lộ trình [Auto] V3 cho 1 Class từ giao diện UI
static int rolRestoreBuiltinRoutesForClass(ROLSettings *cfg, NSString *clsCode, BOOL replaceManual) {
    if (!cfg || clsCode.length == 0) return 0;
    int added = 0;
    @synchronized(cfg) {
        added = rolSeedBuiltinV3RoutesForClass(cfg.customSavedRoutes, clsCode, replaceManual);
        rolSortSavedRoutesInPlace(cfg.customSavedRoutes);
        savePersistentCustomRoutes(cfg.customSavedRoutes);
    }
    [cfg save];
    return added;
}

// Van an toàn khi tử vong >= 2 lần trong 3 phút ở bãi hiện tại -> tạm hạ xuống lộ trình bậc thấp hơn liền kề trong 10 phút
static BOOL rolTriggerRouteStepDown(ROLSettings *cfg, NSTimeInterval now) {
    if (!cfg || !cfg.autoSelectRouteByLevel || cfg.heroLevel <= 7) return NO;
    NSString *heroCls = rolDetectHeroClassCode(cfg);
    if (heroCls.length == 0) return NO;
    int effLv = (s_routeStepDownUntil > now && s_routeStepDownMaxLv > 0)
        ? MIN((int)cfg.heroLevel, s_routeStepDownMaxLv)
        : (int)cfg.heroLevel;
    NSDictionary *curRoute = rolFindMatchingSavedRouteForLevel(cfg, effLv);
    int curMinLv = curRoute && curRoute[@"min_level"] ? [curRoute[@"min_level"] intValue] : effLv;
    if (curMinLv <= 1) return NO;

    NSDictionary *prevRoute = nil;
    int bestPrevMax = -1;
    @synchronized(cfg) {
        for (NSDictionary *r in cfg.customSavedRoutes) {
            if (![r isKindOfClass:[NSDictionary class]]) continue;
            if (![rolRouteClassCodeFromDict(r) isEqualToString:heroCls]) continue;
            if (r[@"max_level"] == nil) continue;
            int rMax = [r[@"max_level"] intValue];
            if (rMax < curMinLv && rMax > bestPrevMax) {
                bestPrevMax = rMax;
                prevRoute = r;
            }
        }
    }
    if (!prevRoute || bestPrevMax <= 0) return NO;

    s_routeStepDownMaxLv = bestPrevMax;
    s_routeStepDownUntil = now + 600.0; // Hạ bãi an toàn 10 phút rồi tự quay lại
    ROL_Log(@"[ROLAuto Safety] 🛡️ Chết liên tiếp tại bãi Lv%d+ -> Tạm hạ xuống bãi an toàn [%@] trong 10 phút!",
            curMinLv, rolFormatSavedRouteDisplayTitle(prevRoute));
    return rolApplySavedRoute(prevRoute, cfg, YES);
}

// Đảm bảo nhân vật luôn được gán đúng lộ trình (Auto khớp Class+Level hoặc Manual đang chọn ở tab Điều khiển), đặc biệt sau khi về Lorencia/Noria mua HP/MP!
// LƯU Ý: Khi nhân vật đạt Lv 150 và đang săn vật phẩm Nhiệm Vụ Chuyển Chức (Q150), lộ trình bãi săn Q150 (Lost Tower / Atlans) luôn được ưu tiên hơn!
static BOOL rolEnsureActiveRouteApplied(ROLSettings *cfg, BOOL triggerNavAndWarp) {
    if (!cfg) return NO;
    if (isQ150HuntPriorityActive(cfg)) {
        return NO;
    }
    rolMigrateSavedRoutesClassToDK(cfg.customSavedRoutes);
    NSDictionary *targetRoute = nil;
    NSString *curActiveId = nil;
    NSString *curTargetMapName = nil;
    NSUInteger curWpCount = 0;
    @synchronized(cfg) {
        curActiveId = [cfg.activeSavedRouteId copy];
        curTargetMapName = [cfg.targetMapName copy];
        curWpCount = cfg.customPatrolWaypoints.count;
        if (!cfg.autoSelectRouteByLevel && curActiveId.length > 0) {
            for (NSDictionary *r in cfg.customSavedRoutes) {
                if ([r isKindOfClass:[NSDictionary class]] && [r[@"id"] isEqualToString:curActiveId]) {
                    targetRoute = r;
                    break;
                }
            }
        }
    }
    if (cfg.autoSelectRouteByLevel) {
        if (cfg.heroLevel > 0) {
            NSTimeInterval nowStep = [NSDate timeIntervalSinceReferenceDate];
            int effectiveLevel = (int)cfg.heroLevel;
            if (s_routeStepDownUntil > 0) {
                if (nowStep < s_routeStepDownUntil && s_routeStepDownMaxLv > 0) {
                    effectiveLevel = MIN(effectiveLevel, s_routeStepDownMaxLv);
                } else {
                    s_routeStepDownUntil = 0;
                    s_routeStepDownMaxLv = 0;
                }
            }
            // Ưu tiên 1: Lộ trình người dùng tự vẽ / bộ Auto V3 khớp Class + Level
            targetRoute = rolFindMatchingSavedRouteForLevel(cfg, effectiveLevel);
            // Ưu tiên 2: Lộ trình chuẩn tích hợp sẵn theo Class + Level
            if (!targetRoute) {
                targetRoute = rolBuildDefaultClassRouteForLevel(cfg, effectiveLevel);
            }
        }
    }
    if (!targetRoute) return NO;
    int routeMapId = rolRouteMapIdFromDict(targetRoute);
    int curTargetMapId = getMapIndexFromName(curTargetMapName);
    if (curTargetMapId == 30) curTargetMapId = 51;
    BOOL sameId = [curActiveId isEqualToString:(targetRoute[@"id"] ?: @"")];
    BOOL needsApply = (!sameId || curTargetMapId != routeMapId || curWpCount == 0);
    if (needsApply) {
        return rolApplySavedRoute(targetRoute, cfg, triggerNavAndWarp);
    }
    return YES;
}

// ==============================================================================
// WALKABILITY GRID CACHE (128x128 STEP=2) CHO BẢN ĐỒ 2D TRỰC QUAN
// Trục tọa độ chuẩn 100% với game:
//   gx = tx / 2 (0..127, Trái -> Phải)
//   gy = ty / 2 (0..127, Dưới -> Trên)
//   Trong bitmap CGImage: row = 127 - gy (row 0 = trên cùng = Y=254 Bắc), col = gx (col 0 = trái = X=0 Tây)
// ==============================================================================
static NSString *rolMapGridCachePath(int mapId) {
    if (mapId == 30) mapId = 51;
    return [getContainerDocumentsPath() stringByAppendingPathComponent:
            [NSString stringWithFormat:@"rol_mapgrid_%d.bin", mapId]];
}

static bool rolCaptureAndCacheWalkGrid(void *bootstrap, int mapId, uint8_t outGrid[128 * 128]) {
    if (!bootstrap || mapId < 0) return false;
    int curM = getCurrentMapIndex(bootstrap);
    if (curM == 30) curM = 51;
    int reqM = (mapId == 30) ? 51 : mapId;
    if (curM != reqM) return false;

    SafeAStar::checkAndInvalidateCache(curM);
    int walkableCount = 0;
    for (int gy = 0; gy < 128; gy++) {
        int ty = gy * 2;
        for (int gx = 0; gx < 128; gx++) {
            int tx = gx * 2;
            bool w = SafeAStar::isRawWalkable(bootstrap, tx, ty);
            outGrid[gy * 128 + gx] = w ? 1 : 0;
            if (w) walkableCount++;
        }
    }
    if (walkableCount > 40) {
        NSData *d = [NSData dataWithBytes:outGrid length:128 * 128];
        [d writeToFile:rolMapGridCachePath(reqM) atomically:YES];
        return true;
    }
    return false;
}

static bool rolLoadWalkGridForMap(void *bootstrap, int mapId, uint8_t outGrid[128 * 128]) {
    NSData *d = [NSData dataWithContentsOfFile:rolMapGridCachePath(mapId)];
    if (d && d.length == 128 * 128) {
        memcpy(outGrid, d.bytes, 128 * 128);
        return true;
    }
    NSString *mapDump = [NSTemporaryDirectory() stringByAppendingPathComponent:
                         [NSString stringWithFormat:@"rol_map_%d_walkable.bin", mapId]];
    NSData *fullMap = [NSData dataWithContentsOfFile:mapDump];
    if (fullMap.length == 256 * 256) {
        const uint8_t *cells = (const uint8_t *)fullMap.bytes;
        for (int y = 0; y < 128; ++y) {
            for (int x = 0; x < 128; ++x) {
                outGrid[y * 128 + x] = cells[(y * 2) * 256 + x * 2];
            }
        }
        return true;
    }
    if (rolCaptureAndCacheWalkGrid(bootstrap, mapId, outGrid)) return true;
    memset(outGrid, 0, 128 * 128);
    return false;
}

static UIImage *rolBuildTerrainImageFromGrid(const uint8_t grid[128 * 128], int mapId) {
    uint8_t *rgba = (uint8_t *)calloc(128 * 128 * 4, 1);
    if (!rgba) return nil;
    int sMinX, sMaxX, sMinY, sMaxY;
    rolGetSafezoneBoundsForMap(mapId, &sMinX, &sMaxX, &sMinY, &sMaxY);

    for (int row = 0; row < 128; row++) {
        // row 0 = TOP của ảnh = Bắc (Y = 254), row 127 = BOTTOM của ảnh = Nam (Y = 0)
        int gy = 127 - row;
        int ty = gy * 2;
        for (int col = 0; col < 128; col++) {
            // col 0 = TRÁI của ảnh = Tây (X = 0), col 127 = PHẢI của ảnh = Đông (X = 254)
            int gx = col;
            int tx = gx * 2;
            bool w = (grid[gy * 128 + gx] != 0);
            bool inSafe = (sMinX >= 0 && tx >= sMinX && tx <= sMaxX && ty >= sMinY && ty <= sMaxY);
            size_t idx = (size_t)(row * 128 + col) * 4;
            if (w) {
                if (inSafe) {
                    rgba[idx + 0] = 52;  rgba[idx + 1] = 126; rgba[idx + 2] = 188; rgba[idx + 3] = 255;
                } else {
                    rgba[idx + 0] = 58;  rgba[idx + 1] = 104; rgba[idx + 2] = 82;  rgba[idx + 3] = 255;
                }
            } else {
                rgba[idx + 0] = 18;  rgba[idx + 1] = 24;  rgba[idx + 2] = 34;  rgba[idx + 3] = 255;
            }
        }
    }

    CGColorSpaceRef cs = CGColorSpaceCreateDeviceRGB();
    CGContextRef ctx = CGBitmapContextCreate(rgba, 128, 128, 8, 128 * 4, cs, kCGImageAlphaPremultipliedLast);
    CGImageRef cgImg = ctx ? CGBitmapContextCreateImage(ctx) : NULL;
    UIImage *img = cgImg ? [UIImage imageWithCGImage:cgImg] : nil;
    if (cgImg) CGImageRelease(cgImg);
    if (ctx) CGContextRelease(ctx);
    CGColorSpaceRelease(cs);
    free(rgba);
    return img;
}

// ==============================================================================
// CANVAS VẼ BẢN ĐỒ 2D TƯƠNG TÁC (CHẠM ĐỂ GHIM ĐIỂM, CHẠM LẠI VÀO ĐIỂM ĐỂ XÓA)
// ==============================================================================
static bool rolPresetMatchesMap(const ROLLevelPatrolPreset &preset, int mapId, int moveIndex) {
    NSString *name = [NSString stringWithUTF8String:preset.mapName];
    int presetMap = getMapIndexFromName(name);
    if (presetMap == 30) presetMap = 51;
    if (mapId == 30) mapId = 51;
    if (presetMap != mapId) return false;
    return moveIndex == 0 || getMoveIndexForWarp(name, mapId, preset.points[0]) == moveIndex;
}

static CGRect rolRouteViewBounds(int mapId, int moveIndex) {
    CGRect bounds = CGRectMake(0, 0, 255, 255);
    if (!rolRouteGate(mapId, moveIndex)) return bounds;
    switch (moveIndex) {
        case 12: bounds = CGRectMake(120, 0, 135, 104); break;   // Atlans 2
        case 13: bounds = CGRectMake(0, 105, 255, 150); break;   // Atlans 3
        case 15: bounds = CGRectMake(161, 160, 94, 95); break;   // Lost Tower 2
        case 16: bounds = CGRectMake(71, 145, 89, 110); break;   // Lost Tower 3
        case 17: bounds = CGRectMake(71, 70, 89, 74); break;     // Lost Tower 4
        case 18: bounds = CGRectMake(71, 0, 89, 69); break;      // Lost Tower 5
        case 19: bounds = CGRectMake(0, 0, 70, 69); break;       // Lost Tower 6
        case 20: bounds = CGRectMake(0, 70, 70, 185); break;     // Lost Tower 7
        default: return bounds;
    }

    // Giữ toàn bộ điểm của tuyến mẫu đi qua ranh giới giữa hai phân khu.
    for (const auto &preset : g_levelPatrolPresets) {
        if (!rolPresetMatchesMap(preset, mapId, moveIndex)) continue;
        for (int i = 0; i < preset.pointCount; ++i) {
            TileCoord point = preset.points[i];
            bounds = CGRectUnion(bounds, CGRectMake(point.x - 1, point.y - 1, 2, 2));
        }
    }
    return CGRectIntersection(bounds, CGRectMake(0, 0, 255, 255));
}

static bool rolRouteViewContainsTile(CGRect bounds, TileCoord tile) {
    return tile.x >= CGRectGetMinX(bounds) && tile.x <= CGRectGetMaxX(bounds) &&
           tile.y >= CGRectGetMinY(bounds) && tile.y <= CGRectGetMaxY(bounds);
}

@interface ROLRouteMapCanvasView : UIView <UIGestureRecognizerDelegate> {
    uint8_t _walkGrid[128 * 128];
    BOOL _hasWalkGrid;
    NSInteger _draggingPinIdx;
    TileCoord _dragPreviewTile;
    CGFloat _mapZoom;
    CGPoint _mapOffset;
    CGPoint _pinchCenter;
    CGRect _tileBounds;
    UIPinchGestureRecognizer *_mapPinch;
    UIButton *_zoomInButton;
    UIButton *_zoomOutButton;
    std::vector<TileCoord> _referencePoints;
}
@property (nonatomic, assign) int mapId;
@property (nonatomic, assign) int mapMoveIndex;
@property (nonatomic, strong) UIImage *terrainImage;
@property (nonatomic, strong) NSMutableArray<NSDictionary *> *pins; // @{@"x":@(x), @"y":@(y)}
@property (nonatomic, assign) TileCoord heroCoord;
@property (nonatomic, assign) BOOL heroOnThisMap;
@property (nonatomic, copy) void (^onPinsChanged)(NSString *lastActionMsg);
- (void)reloadMapData;
- (void)addPinAtTile:(TileCoord)tile;
@end

@implementation ROLRouteMapCanvasView

static constexpr CGFloat kRouteMapMaxZoom = 8.0;

- (instancetype)initWithFrame:(CGRect)frame {
    self = [super initWithFrame:frame];
    if (self) {
        self.backgroundColor = [UIColor colorWithRed:0.06 green:0.09 blue:0.14 alpha:1.0];
        self.layer.cornerRadius = 6.0;
        self.layer.borderWidth = 1.5;
        self.layer.borderColor = [UIColor colorWithRed:0.25 green:0.55 blue:0.85 alpha:0.9].CGColor;
        self.clipsToBounds = YES;
        self.multipleTouchEnabled = YES;
        self.pins = [NSMutableArray array];
        _draggingPinIdx = -1;
        _mapZoom = 1.0;
        _tileBounds = CGRectMake(0, 0, 255, 255);
        UITapGestureRecognizer *tap = [[UITapGestureRecognizer alloc] initWithTarget:self action:@selector(handleMapTap:)];
        tap.delegate = self;
        [self addGestureRecognizer:tap];
        UIPanGestureRecognizer *pan = [[UIPanGestureRecognizer alloc] initWithTarget:self action:@selector(handleMapPan:)];
        pan.maximumNumberOfTouches = 1;
        pan.delegate = self;
        [self addGestureRecognizer:pan];
        _mapPinch = [[UIPinchGestureRecognizer alloc] initWithTarget:self action:@selector(handleMapPinch:)];
        _mapPinch.delegate = self;
        [self addGestureRecognizer:_mapPinch];

        _zoomOutButton = [self makeZoomButton:@"−" label:@"Thu nhỏ bản đồ" action:@selector(zoomOutTapped)];
        _zoomInButton = [self makeZoomButton:@"+" label:@"Phóng to bản đồ" action:@selector(zoomInTapped)];
        _zoomOutButton.enabled = NO;
    }
    return self;
}

- (UIButton *)makeZoomButton:(NSString *)title label:(NSString *)label action:(SEL)action {
    UIButton *button = [UIButton buttonWithType:UIButtonTypeSystem];
    button.backgroundColor = [UIColor colorWithRed:0.13 green:0.24 blue:0.38 alpha:1.0];
    button.layer.cornerRadius = 4.0;
    button.titleLabel.font = [UIFont boldSystemFontOfSize:18.0];
    button.accessibilityLabel = label;
    [button setTitle:title forState:UIControlStateNormal];
    [button setTitleColor:[UIColor whiteColor] forState:UIControlStateNormal];
    [button setTitleColor:[UIColor colorWithWhite:1.0 alpha:0.35] forState:UIControlStateDisabled];
    [button addTarget:self action:action forControlEvents:UIControlEventTouchUpInside];
    [self addSubview:button];
    return button;
}

- (void)layoutSubviews {
    [super layoutSubviews];
    CGFloat right = CGRectGetMaxX(self.bounds);
    _zoomOutButton.frame = CGRectMake(right - 74.0, 4.0, 32.0, 28.0);
    _zoomInButton.frame = CGRectMake(right - 38.0, 4.0, 32.0, 28.0);
    [self setMapOffsetClamped:_mapOffset];
}

- (CGRect)mapViewportRect {
    CGFloat padL = 22.0, padR = 10.0, padT = 36.0, padB = 28.0;
    CGFloat availW = MAX(40.0, self.bounds.size.width - padL - padR);
    CGFloat availH = MAX(40.0, self.bounds.size.height - padT - padB);
    CGFloat scale = MIN(availW / _tileBounds.size.width, availH / _tileBounds.size.height);
    CGFloat width = _tileBounds.size.width * scale;
    CGFloat height = _tileBounds.size.height * scale;
    return CGRectMake(padL + (availW - width) * 0.5, padT + (availH - height) * 0.5, width, height);
}

- (CGRect)mapPlotRect {
    CGRect viewport = [self mapViewportRect];
    CGFloat scale = viewport.size.width * _mapZoom / _tileBounds.size.width;
    return CGRectMake(viewport.origin.x + _mapOffset.x - CGRectGetMinX(_tileBounds) * scale,
                      viewport.origin.y + _mapOffset.y - (255.0 - CGRectGetMaxY(_tileBounds)) * scale,
                      255.0 * scale, 255.0 * scale);
}

- (void)setMapOffsetClamped:(CGPoint)offset {
    CGSize size = [self mapViewportRect].size;
    _mapOffset.x = MIN(0.0, MAX(size.width * (1.0 - _mapZoom), offset.x));
    _mapOffset.y = MIN(0.0, MAX(size.height * (1.0 - _mapZoom), offset.y));
}

- (void)updateZoom:(CGFloat)scale fromPoint:(CGPoint)previousCenter toPoint:(CGPoint)center {
    CGRect viewport = [self mapViewportRect];
    CGFloat nextZoom = MIN(kRouteMapMaxZoom, MAX(1.0, scale));
    CGFloat ratio = nextZoom / _mapZoom;
    CGFloat oldX = previousCenter.x - viewport.origin.x - _mapOffset.x;
    CGFloat oldY = previousCenter.y - viewport.origin.y - _mapOffset.y;
    _mapZoom = nextZoom;
    [self setMapOffsetClamped:CGPointMake(center.x - viewport.origin.x - oldX * ratio,
                                         center.y - viewport.origin.y - oldY * ratio)];
    _zoomOutButton.enabled = (_mapZoom > 1.0);
    _zoomInButton.enabled = (_mapZoom < kRouteMapMaxZoom);
    [self setNeedsDisplay];
}

- (void)zoomAroundMapCenterBy:(CGFloat)factor {
    CGRect viewport = [self mapViewportRect];
    CGPoint center = CGPointMake(CGRectGetMidX(viewport), CGRectGetMidY(viewport));
    [self updateZoom:_mapZoom * factor fromPoint:center toPoint:center];
}

- (void)zoomInTapped {
    [self zoomAroundMapCenterBy:2.0];
}

- (void)zoomOutTapped {
    [self zoomAroundMapCenterBy:0.5];
}

- (BOOL)gestureRecognizer:(UIGestureRecognizer *)gesture shouldReceiveTouch:(UITouch *)touch {
    return (touch.view == self);
}

- (BOOL)gestureRecognizerShouldBegin:(UIGestureRecognizer *)gesture {
    CGPoint start = [gesture locationInView:self];
    if ([gesture isKindOfClass:[UIPanGestureRecognizer class]]) {
        CGPoint delta = [(UIPanGestureRecognizer *)gesture translationInView:self];
        start.x -= delta.x;
        start.y -= delta.y;
        return CGRectContainsPoint([self mapViewportRect], start) &&
               (_mapZoom > 1.0 || [self pinIndexNearPoint:start within:18.0] >= 0);
    }
    return (gesture != _mapPinch || CGRectContainsPoint([self mapViewportRect], start));
}

- (BOOL)gestureRecognizer:(UIGestureRecognizer *)gesture
        shouldRecognizeSimultaneouslyWithGestureRecognizer:(UIGestureRecognizer *)other {
    return (gesture == _mapPinch && [other isKindOfClass:[UIPanGestureRecognizer class]]) ||
           (other == _mapPinch && [gesture isKindOfClass:[UIPanGestureRecognizer class]]);
}

- (void)handleMapPinch:(UIPinchGestureRecognizer *)gr {
    CGPoint center = [gr locationInView:self];
    if (gr.state == UIGestureRecognizerStateBegan) {
        _pinchCenter = center;
        _draggingPinIdx = -1;
        gr.scale = 1.0;
        [self setNeedsDisplay];
    } else if (gr.state == UIGestureRecognizerStateChanged) {
        [self updateZoom:_mapZoom * gr.scale fromPoint:_pinchCenter toPoint:center];
        _pinchCenter = center;
        gr.scale = 1.0;
    }
}

// Game tile (tx: 0..255 Tây->Đông, ty: 0..255 Nam->Bắc) -> UIView point
- (CGPoint)tileToViewPointX:(int)tx y:(int)ty {
    CGRect r = [self mapPlotRect];
    CGFloat px = r.origin.x + ((CGFloat)tx / 255.0) * r.size.width;
    CGFloat py = r.origin.y + (1.0 - (CGFloat)ty / 255.0) * r.size.height;
    return CGPointMake(px, py);
}

// UIView point -> Game tile (tọa độ hợp lệ: 1..255)
- (TileCoord)viewPointToTile:(CGPoint)pt {
    CGRect r = [self mapPlotRect];
    double nx = (pt.x - r.origin.x) / MAX(1.0, r.size.width);
    double ny = 1.0 - ((pt.y - r.origin.y) / MAX(1.0, r.size.height));
    int tx = (int)lround(nx * 255.0);
    int ty = (int)lround(ny * 255.0);
    tx = MIN((int)CGRectGetMaxX(_tileBounds), MAX(MAX(1, (int)CGRectGetMinX(_tileBounds)), tx));
    ty = MIN((int)CGRectGetMaxY(_tileBounds), MAX(MAX(1, (int)CGRectGetMinY(_tileBounds)), ty));
    return (TileCoord){ tx, ty };
}

- (TileCoord)snapTileToWalkGrid:(TileCoord)pt {
    if (!_hasWalkGrid) return pt;
    int gx0 = MIN(127, MAX(0, pt.x / 2));
    int gy0 = MIN(127, MAX(0, pt.y / 2));
    if (_walkGrid[gy0 * 128 + gx0] != 0) {
        if (self.heroOnThisMap && g_bootstrapInstance) {
            return SafeAStar::snapToWalkable(g_bootstrapInstance, pt);
        }
        return pt;
    }
    for (int rad = 1; rad <= 5; rad++) {
        for (int dy = -rad; dy <= rad; dy++) {
            for (int dx = -rad; dx <= rad; dx++) {
                if (abs(dx) != rad && abs(dy) != rad) continue;
                int gx = gx0 + dx, gy = gy0 + dy;
                if (gx < 1 || gx > 126 || gy < 1 || gy > 126) continue;
                if (_walkGrid[gy * 128 + gx] != 0) {
                    TileCoord cand = { gx * 2, gy * 2 };
                    if (self.heroOnThisMap && g_bootstrapInstance) {
                        return SafeAStar::snapToWalkable(g_bootstrapInstance, cand);
                    }
                    return cand;
                }
            }
        }
    }
    return pt;
}

- (void)reloadMapData {
    int curMap = g_bootstrapInstance ? getCurrentMapIndex(g_bootstrapInstance) : -1;
    if (curMap == 30) curMap = 51;
    int reqM = (self.mapId == 30) ? 51 : self.mapId;
    _tileBounds = rolRouteViewBounds(reqM, self.mapMoveIndex);
    [self setMapOffsetClamped:_mapOffset];
    self.heroOnThisMap = (curMap == reqM);
    if (self.heroOnThisMap && g_bootstrapInstance) {
        self.heroCoord = getHeroCurrentCoord(g_bootstrapInstance);
    } else {
        self.heroCoord = (TileCoord){ 0, 0 };
    }
    _hasWalkGrid = rolLoadWalkGridForMap(g_bootstrapInstance, reqM, _walkGrid) ? YES : NO;
    self.terrainImage = _hasWalkGrid ? rolBuildTerrainImageFromGrid(_walkGrid, reqM) : nil;
    _referencePoints.clear();
    for (int p = 0; p < g_levelPatrolPresetCount; p++) {
        const auto &preset = g_levelPatrolPresets[p];
        if (rolPresetMatchesMap(preset, reqM, self.mapMoveIndex)) {
            _referencePoints.insert(_referencePoints.end(), preset.points, preset.points + preset.pointCount);
        }
    }
    [self setNeedsDisplay];
}

- (NSInteger)pinIndexNearPoint:(CGPoint)pt within:(CGFloat)radius {
    NSInteger hitIdx = -1;
    CGFloat bestHitD = radius;
    for (NSInteger i = (NSInteger)self.pins.count - 1; i >= 0; i--) {
        NSDictionary *p = self.pins[i];
        CGPoint pp = [self tileToViewPointX:[p[@"x"] intValue] y:[p[@"y"] intValue]];
        CGFloat d = hypot(pt.x - pp.x, pt.y - pp.y);
        if (d < bestHitD) {
            bestHitD = d;
            hitIdx = i;
        }
    }
    return hitIdx;
}

- (void)handleMapTap:(UITapGestureRecognizer *)gr {
    CGPoint pt = [gr locationInView:self];
    if (!CGRectContainsPoint(CGRectInset([self mapViewportRect], -2.0, -2.0), pt)) return;

    NSInteger hitIdx = [self pinIndexNearPoint:pt within:(_mapZoom > 1.0 ? 7.5 : 13.5)];
    if (hitIdx >= 0) {
        NSDictionary *removed = self.pins[hitIdx];
        [self.pins removeObjectAtIndex:hitIdx];
        [self setNeedsDisplay];
        if (self.onPinsChanged) {
            self.onPinsChanged([NSString stringWithFormat:@"🗑️ Đã bỏ ghim #%ld (%d, %d)",
                                (long)(hitIdx + 1), [removed[@"x"] intValue], [removed[@"y"] intValue]]);
        }
        return;
    }

    TileCoord rawTile = [self viewPointToTile:pt];
    TileCoord snapped = [self snapTileToWalkGrid:rawTile];
    [self addPinAtTile:rolRouteViewContainsTile(_tileBounds, snapped) ? snapped : rawTile];
}

- (void)addPinAtTile:(TileCoord)tile {
    [self.pins addObject:@{ @"x": @(tile.x), @"y": @(tile.y) }];
    [self setNeedsDisplay];
    if (self.onPinsChanged) {
        self.onPinsChanged([NSString stringWithFormat:@"📌 Đã ghim #%lu: (%d, %d)",
                            (unsigned long)self.pins.count, tile.x, tile.y]);
    }
}

- (void)handleMapPan:(UIPanGestureRecognizer *)gr {
    if (_mapPinch.state == UIGestureRecognizerStateBegan || _mapPinch.state == UIGestureRecognizerStateChanged) return;
    CGPoint pt = [gr locationInView:self];
    CGPoint delta = [gr translationInView:self];
    if (gr.state == UIGestureRecognizerStateBegan) {
        CGPoint start = CGPointMake(pt.x - delta.x, pt.y - delta.y);
        _draggingPinIdx = [self pinIndexNearPoint:start within:(_mapZoom > 1.0 ? 10.0 : 18.0)];
        if (_draggingPinIdx >= 0) {
            _dragPreviewTile = [self viewPointToTile:pt];
            [self setNeedsDisplay];
        }
        [gr setTranslation:CGPointZero inView:self];
    } else if (gr.state == UIGestureRecognizerStateCancelled || gr.state == UIGestureRecognizerStateFailed) {
        _draggingPinIdx = -1;
        [self setNeedsDisplay];
    } else if (gr.state == UIGestureRecognizerStateChanged) {
        if (_draggingPinIdx >= 0 && _draggingPinIdx < (NSInteger)self.pins.count) {
            _dragPreviewTile = [self viewPointToTile:pt];
            [self setNeedsDisplay];
        } else if (_mapZoom > 1.0) {
            [self setMapOffsetClamped:CGPointMake(_mapOffset.x + delta.x, _mapOffset.y + delta.y)];
            [gr setTranslation:CGPointZero inView:self];
            [self setNeedsDisplay];
        }
    } else if (gr.state == UIGestureRecognizerStateEnded) {
        if (_draggingPinIdx >= 0 && _draggingPinIdx < (NSInteger)self.pins.count) {
            TileCoord rawTile = [self viewPointToTile:pt];
            TileCoord snapped = [self snapTileToWalkGrid:rawTile];
            if (!rolRouteViewContainsTile(_tileBounds, snapped)) snapped = rawTile;
            self.pins[_draggingPinIdx] = @{ @"x": @(snapped.x), @"y": @(snapped.y) };
            NSInteger movedIdx = _draggingPinIdx;
            _draggingPinIdx = -1;
            [self setNeedsDisplay];
            if (self.onPinsChanged) {
                self.onPinsChanged([NSString stringWithFormat:@"✋ Đã dời ghim #%ld -> (%d, %d)",
                                    (long)(movedIdx + 1), snapped.x, snapped.y]);
            }
        } else {
            _draggingPinIdx = -1;
        }
    }
}

- (CGPoint)displayPointForPinAtIndex:(NSUInteger)index {
    if ((NSInteger)index == _draggingPinIdx) {
        return [self tileToViewPointX:_dragPreviewTile.x y:_dragPreviewTile.y];
    }
    NSDictionary *pin = self.pins[index];
    return [self tileToViewPointX:[pin[@"x"] intValue] y:[pin[@"y"] intValue]];
}

- (void)drawRect:(CGRect)rect {
    CGContextRef ctx = UIGraphicsGetCurrentContext();
    if (!ctx) return;

    CGRect viewport = [self mapViewportRect];
    CGRect r = [self mapPlotRect];
    int reqM = (self.mapId == 30) ? 51 : self.mapId;
    CGContextSaveGState(ctx);
    CGContextClipToRect(ctx, viewport);

    // 1. Nền bản đồ (ảnh địa hình thực nếu đã có cache / đang đứng trên map, hoặc khung radar)
    if (self.terrainImage) {
        CGContextSaveGState(ctx);
        CGContextSetInterpolationQuality(ctx, kCGInterpolationNone);
        [self.terrainImage drawInRect:r];
        CGContextRestoreGState(ctx);
    } else {
        [[UIColor colorWithRed:0.09 green:0.13 blue:0.19 alpha:1.0] setFill];
        CGContextFillRect(ctx, r);
    }

    // 2. Vẽ vùng SafeZone làng (xanh dương mờ)
    int sMinX, sMaxX, sMinY, sMaxY;
    rolGetSafezoneBoundsForMap(reqM, &sMinX, &sMaxX, &sMinY, &sMaxY);
    if (sMinX >= 0) {
        CGPoint pTL = [self tileToViewPointX:sMinX y:sMaxY];
        CGPoint pBR = [self tileToViewPointX:sMaxX y:sMinY];
        CGRect safeR = CGRectMake(pTL.x, pTL.y, pBR.x - pTL.x, pBR.y - pTL.y);
        [[UIColor colorWithRed:0.15 green:0.55 blue:0.95 alpha:0.28] setFill];
        CGContextFillRect(ctx, safeR);
        [[UIColor colorWithRed:0.35 green:0.75 blue:1.0 alpha:0.8] setStroke];
        CGContextSetLineWidth(ctx, 1.0);
        CGContextStrokeRect(ctx, safeR);
    }

    // Lưới chi tiết hơn khi phóng to. Nhãn trục nằm ngoài vùng cắt.
    [[UIColor colorWithWhite:1.0 alpha:0.15] setStroke];
    CGContextSetLineWidth(ctx, 0.5);
    int gridStep = (_mapZoom >= 4.0) ? 8 : ((_mapZoom >= 2.0) ? 16 : 32);
    for (int t = 0; t <= 256; t += gridStep) {
        int ct = (t > 255) ? 255 : t;
        CGPoint pxBot = [self tileToViewPointX:ct y:0];
        CGContextMoveToPoint(ctx, pxBot.x, CGRectGetMinY(viewport));
        CGContextAddLineToPoint(ctx, pxBot.x, CGRectGetMaxY(viewport));

        CGPoint pyLeft = [self tileToViewPointX:0 y:ct];
        CGContextMoveToPoint(ctx, CGRectGetMinX(viewport), pyLeft.y);
        CGContextAddLineToPoint(ctx, CGRectGetMaxX(viewport), pyLeft.y);
    }
    CGContextStrokePath(ctx);

    // Chấm xanh mờ là mốc tuần tra từ các lộ trình có sẵn.
    [[UIColor colorWithRed:0.35 green:0.95 blue:0.55 alpha:0.35] setFill];
    for (TileCoord wp : _referencePoints) {
        CGPoint pt = [self tileToViewPointX:wp.x y:wp.y];
        CGContextFillEllipseInRect(ctx, CGRectMake(pt.x - 2.0, pt.y - 2.0, 4.0, 4.0));
    }

    // 5. Vẽ các cổng Warp của map (vàng kim) + NPC quan trọng (Amy / Lala / Alex / Herald)
    NSDictionary *gateAttr = @{
        NSFontAttributeName: [UIFont boldSystemFontOfSize:7.5],
        NSForegroundColorAttributeName: [UIColor colorWithRed:1.0 green:0.88 blue:0.30 alpha:1.0]
    };
    for (int g = 0; g < kRolRouteWarpGateCount; g++) {
        if (kRolRouteWarpGates[g].mapId != reqM ||
            (self.mapMoveIndex != 0 && self.mapMoveIndex != kRolRouteWarpGates[g].moveIndex)) continue;
        TileCoord gp = kRolRouteWarpGates[g].landing;
        CGPoint pt = [self tileToViewPointX:gp.x y:gp.y];
        if (!CGRectContainsPoint(CGRectInset(viewport, -4.0, -4.0), pt)) continue;
        [[UIColor colorWithRed:1.0 green:0.82 blue:0.15 alpha:1.0] setFill];
        CGContextFillEllipseInRect(ctx, CGRectMake(pt.x - 4.0, pt.y - 4.0, 8.0, 8.0));
        [[UIColor blackColor] setStroke];
        CGContextSetLineWidth(ctx, 1.0);
        CGContextStrokeEllipseInRect(ctx, CGRectMake(pt.x - 4.0, pt.y - 4.0, 8.0, 8.0));

        NSString *gLbl = [NSString stringWithFormat:@"%s(%d,%d)", kRolRouteWarpGates[g].shortTag, gp.x, gp.y];
        CGFloat lx = MIN(CGRectGetMaxX(viewport) - 52, MAX(viewport.origin.x + 2, pt.x + 5));
        CGFloat ly = MIN(CGRectGetMaxY(viewport) - 11, MAX(viewport.origin.y + 2, pt.y - 6));
        [gLbl drawAtPoint:CGPointMake(lx, ly) withAttributes:gateAttr];
    }

    // Đánh dấu NPC tiếp tế / shop đặc trưng trên Lorencia & Noria
    NSDictionary *npcAttr = @{
        NSFontAttributeName: [UIFont boldSystemFontOfSize:7.0],
        NSForegroundColorAttributeName: [UIColor colorWithRed:0.65 green:0.95 blue:1.0 alpha:1.0]
    };
    if (reqM == 0) {
        struct { const char *lbl; int x; int y; } lorNpcs[] = {
            { "Amy", 134, 131 }, { "Pasi", 118, 113 }, { "Alex", 63, 131 }, { "Herald", 183, 137 }
        };
        for (int i = 0; i < 4; i++) {
            CGPoint pt = [self tileToViewPointX:lorNpcs[i].x y:lorNpcs[i].y];
            [[UIColor cyanColor] setFill];
            CGContextFillRect(ctx, CGRectMake(pt.x - 2.5, pt.y - 2.5, 5.0, 5.0));
            [[NSString stringWithUTF8String:lorNpcs[i].lbl] drawAtPoint:CGPointMake(pt.x + 4, pt.y - 5) withAttributes:npcAttr];
        }
    } else if (reqM == 3) {
        CGPoint pt = [self tileToViewPointX:173 y:125];
        [[UIColor cyanColor] setFill];
        CGContextFillRect(ctx, CGRectMake(pt.x - 2.5, pt.y - 2.5, 5.0, 5.0));
        [@"Lala" drawAtPoint:CGPointMake(pt.x + 4, pt.y - 5) withAttributes:npcAttr];
    }

    // 6. Vẽ vị trí nhân vật hiện tại (chấm xanh lá sáng) nếu đang ở trên map này
    if (self.heroOnThisMap && self.heroCoord.x > 0 && self.heroCoord.y > 0) {
        CGPoint hp = [self tileToViewPointX:self.heroCoord.x y:self.heroCoord.y];
        [[UIColor colorWithRed:0.15 green:1.0 blue:0.35 alpha:0.35] setFill];
        CGContextFillEllipseInRect(ctx, CGRectMake(hp.x - 8, hp.y - 8, 16, 16));
        [[UIColor colorWithRed:0.10 green:1.0 blue:0.35 alpha:1.0] setFill];
        CGContextFillEllipseInRect(ctx, CGRectMake(hp.x - 4, hp.y - 4, 8, 8));
        [[UIColor whiteColor] setStroke];
        CGContextSetLineWidth(ctx, 1.2);
        CGContextStrokeEllipseInRect(ctx, CGRectMake(hp.x - 4, hp.y - 4, 8, 8));
    }

    // 7. Vẽ đường nối nét đứt mờ & các điểm ghim đã đánh số (1..N)
    if (self.pins.count >= 2) {
        CGContextSaveGState(ctx);
        [[UIColor colorWithRed:1.0 green:0.45 blue:0.25 alpha:0.55] setStroke];
        CGContextSetLineWidth(ctx, 1.0);
        CGFloat dash[2] = { 3.0, 3.0 };
        CGContextSetLineDash(ctx, 0, dash, 2);
        for (NSUInteger i = 0; i < self.pins.count; i++) {
            CGPoint pt = [self displayPointForPinAtIndex:i];
            if (i == 0) CGContextMoveToPoint(ctx, pt.x, pt.y);
            else CGContextAddLineToPoint(ctx, pt.x, pt.y);
        }
        CGContextStrokePath(ctx);
        CGContextRestoreGState(ctx);
    }

    NSDictionary *pinNumAttr = @{
        NSFontAttributeName: [UIFont boldSystemFontOfSize:7.5],
        NSForegroundColorAttributeName: [UIColor whiteColor]
    };
    for (NSUInteger i = 0; i < self.pins.count; i++) {
        CGPoint pt = [self displayPointForPinAtIndex:i];
        if (!CGRectContainsPoint(CGRectInset(viewport, -12.0, -12.0), pt)) continue;
        BOOL isDragging = ((NSInteger)i == _draggingPinIdx);
        if (isDragging) {
            [[UIColor colorWithRed:1.0 green:0.85 blue:0.15 alpha:0.45] setFill];
            CGContextFillEllipseInRect(ctx, CGRectMake(pt.x - 11.0, pt.y - 11.0, 22.0, 22.0));
            [[UIColor colorWithRed:1.0 green:0.78 blue:0.10 alpha:1.0] setFill];
        } else {
            [[UIColor colorWithRed:0.92 green:0.18 blue:0.22 alpha:0.95] setFill];
        }
        CGFloat rad = isDragging ? 8.0 : 6.5;
        CGContextFillEllipseInRect(ctx, CGRectMake(pt.x - rad, pt.y - rad, rad * 2.0, rad * 2.0));
        [[UIColor whiteColor] setStroke];
        CGContextSetLineWidth(ctx, isDragging ? 1.8 : 1.2);
        CGContextStrokeEllipseInRect(ctx, CGRectMake(pt.x - rad, pt.y - rad, rad * 2.0, rad * 2.0));

        NSString *numStr = [NSString stringWithFormat:@"%lu", (unsigned long)(i + 1)];
        CGSize sz = [numStr sizeWithAttributes:pinNumAttr];
        [numStr drawAtPoint:CGPointMake(pt.x - sz.width * 0.5, pt.y - sz.height * 0.5) withAttributes:pinNumAttr];
    }
    CGContextRestoreGState(ctx);

    [[UIColor colorWithRed:0.35 green:0.65 blue:0.95 alpha:0.85] setStroke];
    CGContextSetLineWidth(ctx, 1.0);
    CGContextStrokeRect(ctx, viewport);

    NSDictionary *tickAttr = @{
        NSFontAttributeName: [UIFont monospacedDigitSystemFontOfSize:8.0 weight:UIFontWeightMedium],
        NSForegroundColorAttributeName: [UIColor colorWithWhite:0.78 alpha:1.0]
    };
    for (int t = 0; t <= 256; t += 2 * gridStep) {
        int coord = MIN(t, 255);
        CGPoint position = [self tileToViewPointX:coord y:coord];
        NSString *label = [NSString stringWithFormat:@"%d", coord];
        if (position.x >= CGRectGetMinX(viewport) && position.x <= CGRectGetMaxX(viewport)) {
            [label drawAtPoint:CGPointMake(position.x - 7.0, CGRectGetMaxY(viewport) + 2.0) withAttributes:tickAttr];
        }
        if (position.y >= CGRectGetMinY(viewport) && position.y <= CGRectGetMaxY(viewport)) {
            [label drawAtPoint:CGPointMake(CGRectGetMinX(viewport) - 20.0, position.y - 5.0) withAttributes:tickAttr];
        }
    }

    NSDictionary *titleAttr = @{
        NSFontAttributeName: [UIFont boldSystemFontOfSize:9.0],
        NSForegroundColorAttributeName: [UIColor colorWithRed:0.55 green:0.90 blue:1.0 alpha:1.0]
    };
    NSString *mapTitle = [NSString stringWithFormat:@"%@ · Bắc ↑", rolRouteMapDisplayName(reqM, self.mapMoveIndex)];
    [mapTitle drawAtPoint:CGPointMake(9.0, 6.0) withAttributes:titleAttr];
    [@"Chụm hai ngón để đổi độ phóng" drawAtPoint:CGPointMake(9.0, 19.0) withAttributes:tickAttr];
    [@"Xanh mờ là mốc tuần tra · Chấm viền trắng là nhân vật"
        drawAtPoint:CGPointMake(9.0, CGRectGetMaxY(self.bounds) - 13.0) withAttributes:tickAttr];
}
@end

// ==============================================================================
// MODAL MỞ BẢN ĐỒ & GHIM ĐIỂM LỘ TRÌNH (ROLRouteMapPickerView)
// ==============================================================================
static bool rolParseRouteCoordinate(NSString *text, int *value) {
    NSString *digits = [text stringByTrimmingCharactersInSet:[NSCharacterSet whitespaceAndNewlineCharacterSet]];
    NSCharacterSet *nonDigits = [[NSCharacterSet characterSetWithCharactersInString:@"0123456789"] invertedSet];
    if (digits.length == 0 || [digits rangeOfCharacterFromSet:nonDigits].location != NSNotFound) return false;
    NSInteger coordinate = digits.integerValue;
    if (coordinate < 1 || coordinate > 255) return false;
    *value = (int)coordinate;
    return true;
}

static int rolFindMapTemplatePreset(int mapId, int minLevel, int maxLevel, int moveIndex = 0) {
    if (mapId == 30) mapId = 51;
    int bestIndex = -1;
    int bestOverlap = 0;
    int bestMidpointDistance = 0;
    for (int i = 0; i < g_levelPatrolPresetCount; i++) {
        const ROLLevelPatrolPreset &preset = g_levelPatrolPresets[i];
        if (preset.pointCount <= 0) continue;
        if (!rolPresetMatchesMap(preset, mapId, moveIndex)) continue;

        // Giá trị âm cho biết mẫu nằm ngoài khoảng cấp và cách khoảng đó bao xa.
        int overlap = MIN(maxLevel, preset.maxLevel) - MAX(minLevel, preset.minLevel) + 1;
        int midpointDistance = abs(minLevel + maxLevel - preset.minLevel - preset.maxLevel);
        if (bestIndex < 0 || overlap > bestOverlap ||
            (overlap == bestOverlap && midpointDistance < bestMidpointDistance)) {
            bestIndex = i;
            bestOverlap = overlap;
            bestMidpointDistance = midpointDistance;
        }
    }
    return bestIndex;
}

@interface ROLRouteMapPickerView : UIView
@property (nonatomic, assign) int mapId;
@property (nonatomic, assign) int mapMoveIndex;
@property (nonatomic, assign) int minLevel;
@property (nonatomic, assign) int maxLevel;
@property (nonatomic, strong) ROLRouteMapCanvasView *canvas;
@property (nonatomic, strong) UILabel *lblTitle;
@property (nonatomic, strong) UILabel *lblWarpInfo;
@property (nonatomic, strong) UILabel *lblLastAction;
@property (nonatomic, strong) UITextView *tvPins;
@property (nonatomic, strong) UITextField *coordinateXField;
@property (nonatomic, strong) UITextField *coordinateYField;
@property (nonatomic, copy) void (^onSavePins)(NSArray<NSDictionary *> *savedPins);
+ (void)presentForMapId:(int)mapId
              moveIndex:(int)moveIndex
               minLevel:(int)minLv
               maxLevel:(int)maxLv
            initialPins:(NSArray<NSDictionary *> *)initialPins
                 onSave:(void (^)(NSArray<NSDictionary *> *savedPins))onSave;
@end

@implementation ROLRouteMapPickerView

+ (void)presentForMapId:(int)mapId
              moveIndex:(int)moveIndex
               minLevel:(int)minLv
               maxLevel:(int)maxLv
            initialPins:(NSArray<NSDictionary *> *)initialPins
                 onSave:(void (^)(NSArray<NSDictionary *> *savedPins))onSave {
    dispatch_async(dispatch_get_main_queue(), ^{
        UIWindow *win = nil;
        for (UIWindow *w in [UIApplication sharedApplication].windows) {
            if (!w.hidden && w.isKeyWindow) { win = w; break; }
        }
        if (!win) win = [UIApplication sharedApplication].windows.firstObject;
        if (!win) return;

        ROLRouteMapPickerView *modal = [[ROLRouteMapPickerView alloc] initWithFrame:win.bounds];
        modal.mapId = (mapId == 30) ? 51 : mapId;
        modal.mapMoveIndex = rolRouteGate(modal.mapId, moveIndex) ? moveIndex : 0;
        modal.minLevel = minLv;
        modal.maxLevel = maxLv;
        modal.onSavePins = onSave;
        [modal buildLayoutWithInitialPins:initialPins];
        [win addSubview:modal];
        [win bringSubviewToFront:modal];
    });
}

- (void)buildLayoutWithInitialPins:(NSArray<NSDictionary *> *)initialPins {
    self.backgroundColor = [UIColor colorWithWhite:0.0 alpha:0.78];
    self.autoresizingMask = UIViewAutoresizingFlexibleWidth | UIViewAutoresizingFlexibleHeight;

    CGFloat sw = self.bounds.size.width;
    CGFloat sh = self.bounds.size.height;
    CGFloat cardW = MIN(sw - 16.0, 560.0);
    CGFloat cardH = MIN(sh - 16.0, 340.0);
    UIView *card = [[UIView alloc] initWithFrame:CGRectMake((sw - cardW) * 0.5, (sh - cardH) * 0.5, cardW, cardH)];
    card.backgroundColor = [UIColor colorWithRed:0.09 green:0.12 blue:0.18 alpha:0.98];
    card.layer.cornerRadius = 10.0;
    card.layer.borderWidth = 1.5;
    card.layer.borderColor = [UIColor colorWithRed:0.20 green:0.65 blue:1.0 alpha:0.9].CGColor;
    [self addSubview:card];

    CGFloat sideW = MIN(195.0, MAX(155.0, cardW * 0.36));
    CGFloat mapW = cardW - sideW - 18.0;
    CGFloat mapH = cardH - 16.0;

    _canvas = [[ROLRouteMapCanvasView alloc] initWithFrame:CGRectMake(8, 8, mapW, mapH)];
    _canvas.mapId = self.mapId;
    _canvas.mapMoveIndex = self.mapMoveIndex;
    if ([initialPins isKindOfClass:[NSArray class]]) {
        for (NSDictionary *p in initialPins) {
            if ([p isKindOfClass:[NSDictionary class]]) {
                [_canvas.pins addObject:@{ @"x": @([p[@"x"] intValue]), @"y": @([p[@"y"] intValue]) }];
            }
        }
    }
    __weak typeof(self) weakSelf = self;
    _canvas.onPinsChanged = ^(NSString *lastActionMsg) {
        [weakSelf refreshSidebarWithAction:lastActionMsg];
    };
    [_canvas reloadMapData];
    [card addSubview:_canvas];

    CGFloat sx = mapW + 14.0;
    CGFloat swIn = sideW - 4.0;
    CGFloat y = 8.0;

    _lblTitle = [[UILabel alloc] initWithFrame:CGRectMake(sx, y, swIn, 26)];
    _lblTitle.font = [UIFont boldSystemFontOfSize:10.5];
    _lblTitle.textColor = [UIColor whiteColor];
    _lblTitle.numberOfLines = 2;
    _lblTitle.text = [NSString stringWithFormat:@"🗺️ %@ | Lv %d–%d", rolRouteMapDisplayName(self.mapId, self.mapMoveIndex),
                      self.minLevel, self.maxLevel];
    [card addSubview:_lblTitle];
    y += 28;

    _lblWarpInfo = [[UILabel alloc] initWithFrame:CGRectMake(sx, y, swIn, 26)];
    _lblWarpInfo.font = [UIFont systemFontOfSize:8.5 weight:UIFontWeightSemibold];
    _lblWarpInfo.textColor = [UIColor colorWithRed:1.0 green:0.88 blue:0.35 alpha:1.0];
    _lblWarpInfo.numberOfLines = 2;
    [card addSubview:_lblWarpInfo];
    y += 28;

    _lblLastAction = [[UILabel alloc] initWithFrame:CGRectMake(sx, y, swIn, 16)];
    _lblLastAction.font = [UIFont systemFontOfSize:7.5 weight:UIFontWeightMedium];
    _lblLastAction.textColor = [UIColor colorWithRed:0.45 green:0.95 blue:0.65 alpha:1.0];
    _lblLastAction.text = @"Chạm để ghim hoặc xóa, kéo để dời ghim";
    [card addSubview:_lblLastAction];
    y += 18;

    CGFloat coordinateWidth = floor((swIn - 64.0) / 2.0);
    NSArray<NSString *> *axes = @[@"X", @"Y"];
    NSArray<UITextField *> *fields = @[[[UITextField alloc] init], [[UITextField alloc] init]];
    for (NSUInteger i = 0; i < fields.count; i++) {
        UITextField *field = fields[i];
        field.frame = CGRectMake(sx + i * (coordinateWidth + 4.0), y, coordinateWidth, 28.0);
        field.borderStyle = UITextBorderStyleRoundedRect;
        field.backgroundColor = [UIColor colorWithWhite:1.0 alpha:0.92];
        field.textColor = [UIColor blackColor];
        field.font = [UIFont monospacedDigitSystemFontOfSize:12.0 weight:UIFontWeightMedium];
        field.textAlignment = NSTextAlignmentCenter;
        field.keyboardType = UIKeyboardTypeNumberPad;
        field.accessibilityLabel = [@"Tọa độ " stringByAppendingString:axes[i]];
        field.placeholder = axes[i];
        [card addSubview:field];
    }
    _coordinateXField = fields[0];
    _coordinateYField = fields[1];

    UIButton *btnAddCoordinate = [UIButton buttonWithType:UIButtonTypeSystem];
    CGFloat addX = CGRectGetMaxX(_coordinateYField.frame) + 4.0;
    btnAddCoordinate.frame = CGRectMake(addX, y, sx + swIn - addX, 28.0);
    btnAddCoordinate.backgroundColor = [UIColor colorWithRed:0.12 green:0.45 blue:0.90 alpha:1.0];
    btnAddCoordinate.layer.cornerRadius = 5.0;
    btnAddCoordinate.titleLabel.font = [UIFont boldSystemFontOfSize:10.0];
    [btnAddCoordinate setTitle:@"Thêm điểm" forState:UIControlStateNormal];
    [btnAddCoordinate setTitleColor:[UIColor whiteColor] forState:UIControlStateNormal];
    [btnAddCoordinate addTarget:self action:@selector(addManualCoordinateTapped) forControlEvents:UIControlEventTouchUpInside];
    [card addSubview:btnAddCoordinate];
    y += 34.0;

    CGFloat btnAreaH = 112.0;
    CGFloat tvH = MAX(42.0, cardH - y - btnAreaH - 10.0);
    _tvPins = [[UITextView alloc] initWithFrame:CGRectMake(sx, y, swIn, tvH)];
    _tvPins.backgroundColor = [UIColor colorWithRed:0.05 green:0.07 blue:0.12 alpha:1.0];
    _tvPins.layer.cornerRadius = 5.0;
    _tvPins.layer.borderWidth = 1.0;
    _tvPins.layer.borderColor = [UIColor colorWithWhite:1.0 alpha:0.15].CGColor;
    _tvPins.textColor = [UIColor colorWithWhite:0.90 alpha:1.0];
    _tvPins.font = [UIFont monospacedDigitSystemFontOfSize:8.0 weight:UIFontWeightRegular];
    _tvPins.editable = NO;
    [card addSubview:_tvPins];
    y += tvH + 6.0;

    UIButton *btnPinHere = [UIButton buttonWithType:UIButtonTypeSystem];
    CGFloat templateWidth = 56.0;
    btnPinHere.frame = CGRectMake(sx, y, swIn - templateWidth - 4.0, 23);
    btnPinHere.backgroundColor = [UIColor colorWithRed:0.12 green:0.55 blue:0.32 alpha:1.0];
    btnPinHere.layer.cornerRadius = 5.0;
    [btnPinHere setTitle:@"📍 Ghim chỗ đang đứng" forState:UIControlStateNormal];
    [btnPinHere setTitleColor:[UIColor whiteColor] forState:UIControlStateNormal];
    btnPinHere.titleLabel.font = [UIFont boldSystemFontOfSize:8.5];
    [btnPinHere addTarget:self action:@selector(pinCurrentPosTapped) forControlEvents:UIControlEventTouchUpInside];
    [card addSubview:btnPinHere];

    UIButton *btnTemplate = [UIButton buttonWithType:UIButtonTypeSystem];
    btnTemplate.frame = CGRectMake(sx + swIn - templateWidth, y, templateWidth, 23);
    btnTemplate.backgroundColor = [UIColor colorWithRed:0.34 green:0.33 blue:0.68 alpha:1.0];
    btnTemplate.layer.cornerRadius = 5.0;
    btnTemplate.titleLabel.font = [UIFont boldSystemFontOfSize:9.5];
    [btnTemplate setTitle:@"Mẫu" forState:UIControlStateNormal];
    [btnTemplate setTitleColor:[UIColor whiteColor] forState:UIControlStateNormal];
    btnTemplate.accessibilityHint = @"Thêm lộ trình gợi ý của map vào các điểm đang ghim";
    [btnTemplate addTarget:self action:@selector(addTemplateTapped) forControlEvents:UIControlEventTouchUpInside];
    [card addSubview:btnTemplate];
    y += 27;

    CGFloat thirdW = floor((swIn - 6.0) / 3.0);
    UIButton *btnUndo = [UIButton buttonWithType:UIButtonTypeSystem];
    btnUndo.frame = CGRectMake(sx, y, thirdW, 23);
    btnUndo.backgroundColor = [UIColor colorWithRed:0.82 green:0.48 blue:0.12 alpha:1.0];
    btnUndo.layer.cornerRadius = 5.0;
    [btnUndo setTitle:@"↩️ Lùi" forState:UIControlStateNormal];
    [btnUndo setTitleColor:[UIColor whiteColor] forState:UIControlStateNormal];
    btnUndo.titleLabel.font = [UIFont boldSystemFontOfSize:8.0];
    [btnUndo addTarget:self action:@selector(undoTapped) forControlEvents:UIControlEventTouchUpInside];
    [card addSubview:btnUndo];

    UIButton *btnReverse = [UIButton buttonWithType:UIButtonTypeSystem];
    btnReverse.frame = CGRectMake(sx + thirdW + 3.0, y, thirdW, 23);
    btnReverse.backgroundColor = [UIColor colorWithRed:0.35 green:0.36 blue:0.76 alpha:1.0];
    btnReverse.layer.cornerRadius = 5.0;
    [btnReverse setTitle:@"🔀 Đảo" forState:UIControlStateNormal];
    [btnReverse setTitleColor:[UIColor whiteColor] forState:UIControlStateNormal];
    btnReverse.titleLabel.font = [UIFont boldSystemFontOfSize:8.0];
    [btnReverse addTarget:self action:@selector(reverseTapped) forControlEvents:UIControlEventTouchUpInside];
    [card addSubview:btnReverse];

    UIButton *btnClear = [UIButton buttonWithType:UIButtonTypeSystem];
    btnClear.frame = CGRectMake(sx + (thirdW + 3.0) * 2.0, y, swIn - (thirdW + 3.0) * 2.0, 23);
    btnClear.backgroundColor = [UIColor colorWithRed:0.75 green:0.22 blue:0.22 alpha:1.0];
    btnClear.layer.cornerRadius = 5.0;
    [btnClear setTitle:@"🗑️ Xóa" forState:UIControlStateNormal];
    [btnClear setTitleColor:[UIColor whiteColor] forState:UIControlStateNormal];
    btnClear.titleLabel.font = [UIFont boldSystemFontOfSize:8.0];
    [btnClear addTarget:self action:@selector(clearTapped) forControlEvents:UIControlEventTouchUpInside];
    [card addSubview:btnClear];
    y += 27;

    UIButton *btnSave = [UIButton buttonWithType:UIButtonTypeSystem];
    btnSave.frame = CGRectMake(sx, y, swIn, 26);
    btnSave.backgroundColor = [UIColor colorWithRed:0.12 green:0.45 blue:0.90 alpha:1.0];
    btnSave.layer.cornerRadius = 5.0;
    [btnSave setTitle:@"💾 LƯU LỘ TRÌNH" forState:UIControlStateNormal];
    [btnSave setTitleColor:[UIColor whiteColor] forState:UIControlStateNormal];
    btnSave.titleLabel.font = [UIFont boldSystemFontOfSize:9.5];
    [btnSave addTarget:self action:@selector(saveTapped) forControlEvents:UIControlEventTouchUpInside];
    [card addSubview:btnSave];
    y += 30;

    UIButton *btnClose = [UIButton buttonWithType:UIButtonTypeSystem];
    btnClose.frame = CGRectMake(sx, y, swIn, 22);
    btnClose.backgroundColor = [UIColor colorWithWhite:0.25 alpha:1.0];
    btnClose.layer.cornerRadius = 5.0;
    [btnClose setTitle:@"✕ Đóng (Không lưu)" forState:UIControlStateNormal];
    [btnClose setTitleColor:[UIColor colorWithWhite:0.9 alpha:1.0] forState:UIControlStateNormal];
    btnClose.titleLabel.font = [UIFont boldSystemFontOfSize:8.5];
    [btnClose addTarget:self action:@selector(closeTapped) forControlEvents:UIControlEventTouchUpInside];
    [card addSubview:btnClose];

    [self refreshSidebarWithAction:nil];
}

- (void)refreshSidebarWithAction:(NSString *)msg {
    if (msg.length > 0) _lblLastAction.text = msg;
    NSString *gateName = nil;
    TileCoord gatePt = { 0, 0 };
    rolResolveBestWarpForWaypoints(self.mapId, _canvas.pins, NULL, &gateName, &gatePt, NULL, NULL, NULL, self.mapMoveIndex);
    _lblWarpInfo.text = [NSString stringWithFormat:@"⚡ Cổng warp\n%@ (%d, %d) | %lu điểm",
                         gateName ?: rolRouteMapDisplayName(self.mapId, self.mapMoveIndex),
                         gatePt.x, gatePt.y, (unsigned long)_canvas.pins.count];

    if (_canvas.pins.count == 0) {
        _tvPins.text = @"Chưa ghim điểm nào.\nChạm map, nhập X và Y hoặc bấm Mẫu.";
    } else {
        NSMutableString *ms = [NSMutableString string];
        for (NSUInteger i = 0; i < _canvas.pins.count; i++) {
            NSDictionary *p = _canvas.pins[i];
            [ms appendFormat:@"#%lu: (%d, %d)%@", (unsigned long)(i + 1), [p[@"x"] intValue], [p[@"y"] intValue],
             (i + 1 < _canvas.pins.count) ? ((i % 2 == 1) ? @"\n" : @"   ") : @""];
        }
        _tvPins.text = ms;
    }
}

- (void)addTemplateTapped {
    int presetIndex = rolFindMapTemplatePreset(self.mapId, self.minLevel, self.maxLevel, self.mapMoveIndex);
    if (presetIndex < 0) {
        [self refreshSidebarWithAction:@"Map này chưa có lộ trình mẫu."];
        return;
    }

    NSArray<NSDictionary *> *templatePins = rolBuildWaypointsForV3Spec(presetIndex);
    NSMutableArray<NSDictionary *> *pins = _canvas.pins;
    for (NSUInteger i = 0; i + templatePins.count <= pins.count; i++) {
        if ([pins[i] isEqual:templatePins.firstObject] &&
            [[pins subarrayWithRange:NSMakeRange(i, templatePins.count)] isEqualToArray:templatePins]) {
            [self refreshSidebarWithAction:@"Lộ trình đã có mẫu này."];
            return;
        }
    }

    NSUInteger start = [pins.lastObject isEqual:templatePins.firstObject] ? 1 : 0;
    NSRange added = NSMakeRange(start, templatePins.count - start);
    [pins addObjectsFromArray:[templatePins subarrayWithRange:added]];
    [_canvas setNeedsDisplay];
    [self refreshSidebarWithAction:[NSString stringWithFormat:@"Đã thêm %lu điểm từ mẫu %s", (unsigned long)added.length,
                                    g_levelPatrolPresets[presetIndex].shortLabel]];
}

- (void)addManualCoordinateTapped {
    TileCoord tile = { 0, 0 };
    if (!rolParseRouteCoordinate(_coordinateXField.text, &tile.x)) {
        _lblLastAction.text = @"Nhập X là số nguyên từ 1 đến 255.";
        [_coordinateXField becomeFirstResponder];
        return;
    }
    if (!rolParseRouteCoordinate(_coordinateYField.text, &tile.y)) {
        _lblLastAction.text = @"Nhập Y là số nguyên từ 1 đến 255.";
        [_coordinateYField becomeFirstResponder];
        return;
    }

    if (!rolRouteViewContainsTile(rolRouteViewBounds(self.mapId, self.mapMoveIndex), tile)) {
        [self refreshSidebarWithAction:@"Tọa độ nằm ngoài khu đang mở."];
        return;
    }
    [_canvas addPinAtTile:tile];
    _coordinateXField.text = @"";
    _coordinateYField.text = @"";
    [self endEditing:YES];
}

- (void)pinCurrentPosTapped {
    if (!g_bootstrapInstance) return;
    int curMap = getCurrentMapIndex(g_bootstrapInstance);
    if (curMap == 30) curMap = 51;
    if (curMap != self.mapId) {
        _lblLastAction.text = [NSString stringWithFormat:@"⚠️ Bạn không đứng ở %@!", rolRouteMapBaseName(self.mapId)];
        return;
    }
    TileCoord c = getHeroCurrentCoord(g_bootstrapInstance);
    if (c.x <= 0 || c.y <= 0) return;
    if (!rolRouteViewContainsTile(rolRouteViewBounds(self.mapId, self.mapMoveIndex), c)) {
        [self refreshSidebarWithAction:@"Nhân vật đang ở ngoài khu đang mở."];
        return;
    }
    [_canvas.pins addObject:@{ @"x": @(c.x), @"y": @(c.y) }];
    _canvas.heroCoord = c;
    _canvas.heroOnThisMap = YES;
    [_canvas setNeedsDisplay];
    [self refreshSidebarWithAction:[NSString stringWithFormat:@"📍 Đã ghim vị trí đứng #%lu: (%d,%d)", (unsigned long)_canvas.pins.count, c.x, c.y]];
}

- (void)undoTapped {
    if (_canvas.pins.count == 0) return;
    [_canvas.pins removeLastObject];
    [_canvas setNeedsDisplay];
    [self refreshSidebarWithAction:@"↩️ Đã hoàn tác điểm ghim cuối"];
}

- (void)reverseTapped {
    if (_canvas.pins.count < 2) return;
    NSArray *rev = [[_canvas.pins reverseObjectEnumerator] allObjects];
    [_canvas.pins setArray:rev];
    [_canvas setNeedsDisplay];
    [self refreshSidebarWithAction:@"🔀 Đã đảo ngược thứ tự các điểm ghim"];
}

- (void)clearTapped {
    [_canvas.pins removeAllObjects];
    [_canvas setNeedsDisplay];
    [self refreshSidebarWithAction:@"🗑️ Đã xóa toàn bộ điểm ghim"];
}

- (void)saveTapped {
    NSArray *copyPins = [_canvas.pins copy];
    void (^cb)(NSArray<NSDictionary *> *) = self.onSavePins;
    [self removeFromSuperview];
    if (cb) cb(copyPins);
}

- (void)closeTapped {
    [self removeFromSuperview];
}
@end
