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

typedef struct {
    int mapId;
    const char *name;
    const char *shortName;
} ROLRouteMapOption;

static const ROLRouteMapOption kRolRouteMapOptions[] = {
    {  0, "Lorencia",    "Lorencia" },
    {  3, "Noria",       "Noria" },
    {  2, "Devias",      "Devias" },
    {  1, "Dungeon",     "Dungeon" },
    {  7, "Atlans",      "Atlans" },
    {  4, "Lost Tower",  "Lost Tower" },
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
                                           float *outMinDist) {
    if (mapId == 30) mapId = 51;
    int bestMoveIdx = 2;
    NSString *bestGateName = rolRouteMapBaseName(mapId);
    TileCoord bestLanding = { 128, 128 };
    int bestWpIdx = 0;
    TileCoord bestWp = { 128, 128 };
    float bestDist = 1e9f;

    // Default to first gate of mapId
    for (int g = 0; g < kRolRouteWarpGateCount; g++) {
        if (kRolRouteWarpGates[g].mapId == mapId) {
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
            if (kRolRouteWarpGates[g].mapId != mapId) continue;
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

// Kiểm tra xem (classCode, minLv..maxLv) có bị trùng khoảng level với bất kỳ lộ trình nào khác cùng Class không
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
    rolResolveBestWarpForWaypoints(mapId, wps, NULL, &gateName, NULL, NULL, NULL, NULL);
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
    rolResolveBestWarpForWaypoints(mapId, savedWps, &bestMoveIdx, &bestGateName, &bestGateLanding, &bestWpIdx, &bestWp, &minGateDist);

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
        // Nếu đang ở quá xa các điểm ghim (> khoảng cách từ cổng warp + 45 ô) -> nên warp thẳng đến cổng gần nhất (VD Devias 1 -> Devias 4)!
        if (bestHeroDist > minGateDist + 45.0f) {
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
        if (bestMoveIdx > 0 && (curMapIdx != mapId || needWarpSubzone)) {
            g_remoteCmdWarpMapId = bestMoveIdx;
            g_remoteCmdWarp = YES;
        }
    }

    ROL_Log(@"[ROLAuto Route] 🗺️ Đã kích hoạt lộ trình [%@] -> Warp ưu tiên: %@ (moveIdx=%d), điểm đầu #%d (%d,%d), tổng %lu điểm.",
            rolFormatSavedRouteDisplayTitle(route), cfg.targetMapName, bestMoveIdx,
            startIdx + 1, startCoord.x, startCoord.y, (unsigned long)parsedWps.count);
    return YES;
}

// Tạo lộ trình mặc định tích hợp sẵn theo từng Class + Level (Lv 1 -> 150+):
// - Lv 1–12: Ưu tiên TUYỆT ĐỐI bãi quái nhỏ, đông quái ngay sát cổng thành (Nhện/Rồng con Lorencia, Goblin/Bọ cạp Noria, Thỏ Elbeland) để lên cấp & cày Zen cực nhanh!
// - Lv 13–24: Bãi quái trung ngoài thành; Lv 25+ lên dần Devias 1 -> 2 -> 3/4 -> Atlans 1 (Lv 120–159 đông quái an toàn) -> Atlans 2/3 -> Tarkan -> Aida -> Icarus.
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

    static const TileCoord kLorSmallDense[] = {
        {148, 108}, {155, 106}, {162, 112}, {164, 122}, {162, 134},
        {157, 142}, {146, 103}, {136, 103}, {126, 106}, {154, 118}
    };
    static const TileCoord kNorSmallDense[] = {
        {155, 118}, {152, 108}, {155, 96}, {164, 84}, {176, 82}, {188, 84},
        {204, 92}, {208, 106}, {206, 122}, {196, 136}, {178, 138}, {162, 138}
    };
    static const TileCoord kElbSmallDense[] = {
        {52, 192}, {60, 186}, {68, 180}, {72, 170}, {62, 168}, {52, 174}, {46, 184}, {58, 196}
    };
    static const TileCoord kElbMidDense[] = {
        {52, 165}, {62, 155}, {65, 140}, {76, 148}, {72, 168}, {58, 178},
        {44, 156}, {50, 138}, {70, 126}, {86, 136}, {94, 118}, {108, 92}
    };

    int mapId = 0;
    NSString *mapName = @"Lorencia";
    NSString *tierTag = @"lor_small";
    int presetIdx = -10; // -10: kLorSmallDense, -11: kNorSmallDense, -12: kElbSmallDense, -13: kElbMidDense, >=0: g_levelPatrolPresets

    if (level < 25) {
        if (isElf) {
            mapId = 3; mapName = @"Noria";
            if (level < 13) { presetIdx = -11; tierTag = @"nor_small"; }
            else { presetIdx = 0; tierTag = @"nor_mid"; }
        } else if (isSum && (curMap == 51 || gold >= 2000)) {
            mapId = 51; mapName = @"Elbeland 1";
            if (level < 13) { presetIdx = -12; tierTag = @"elb_small"; }
            else { presetIdx = -13; tierTag = @"elb_mid"; }
        } else {
            mapId = 0; mapName = @"Lorencia";
            if (level < 13) { presetIdx = -10; tierTag = @"lor_small"; }
            else { presetIdx = 1; tierTag = @"lor_mid"; }
        }
    } else if (level < 40) {
        mapId = 2; mapName = @"Devias 1"; presetIdx = 14; tierTag = @"d1";
    } else if (level < 60) {
        mapId = 2; mapName = @"Devias 2"; presetIdx = 15; tierTag = @"d2";
    } else if (level < 95) {
        mapId = 2;
        if (isRanged) { mapName = @"Devias 4"; presetIdx = 3; tierTag = @"d4"; }
        else { mapName = @"Devias 3"; presetIdx = 2; tierTag = @"d3"; }
    } else if (level < 120) {
        mapId = 2; mapName = @"Devias 3"; presetIdx = 16; tierTag = @"d34";
    } else if (level < 160) {
        // Lv 120–159: đánh tập trung tại Atlans 1 bãi đông quái, cực an toàn cho Auto!
        mapId = 7; mapName = @"Atlans 1"; presetIdx = 4; tierTag = @"atl1";
    } else if (level < 195) {
        mapId = 7; mapName = @"Atlans 2"; presetIdx = 7; tierTag = @"atl2";
    } else if (level < 230) {
        mapId = 7; mapName = @"Atlans 3"; presetIdx = 9; tierTag = @"atl3";
    } else if (level < 280) {
        mapId = 8; mapName = @"Tarkan 1"; presetIdx = 10; tierTag = @"tk1";
    } else if (level < 320) {
        mapId = 33; mapName = @"Aida"; presetIdx = 12; tierTag = @"aida";
    } else {
        mapId = 10; mapName = @"Icarus"; presetIdx = 13; tierTag = @"ica";
    }

    // Nếu thiếu 2,000 Zen để Warp sang map mới -> tạm giữ ở bãi quái nhỏ đông quái map tân thủ để farm Zen nhanh trước!
    if (curMap >= 0 && curMap != mapId && gold < 2000) {
        if (curMap == 3) { mapId = 3; mapName = @"Noria"; presetIdx = (level < 15) ? -11 : 0; tierTag = @"zen_nor"; }
        else if (curMap == 51) { mapId = 51; mapName = @"Elbeland 1"; presetIdx = (level < 15) ? -12 : -13; tierTag = @"zen_elb"; }
        else { mapId = 0; mapName = @"Lorencia"; presetIdx = (level < 15) ? -10 : 1; tierTag = @"zen_lor"; }
    }

    NSMutableArray *wps = [NSMutableArray array];
    if (presetIdx == -10) {
        for (int i = 0; i < (int)(sizeof(kLorSmallDense)/sizeof(kLorSmallDense[0])); i++)
            [wps addObject:@{ @"x": @(kLorSmallDense[i].x), @"y": @(kLorSmallDense[i].y) }];
    } else if (presetIdx == -11) {
        for (int i = 0; i < (int)(sizeof(kNorSmallDense)/sizeof(kNorSmallDense[0])); i++)
            [wps addObject:@{ @"x": @(kNorSmallDense[i].x), @"y": @(kNorSmallDense[i].y) }];
    } else if (presetIdx == -12) {
        for (int i = 0; i < (int)(sizeof(kElbSmallDense)/sizeof(kElbSmallDense[0])); i++)
            [wps addObject:@{ @"x": @(kElbSmallDense[i].x), @"y": @(kElbSmallDense[i].y) }];
    } else if (presetIdx == -13) {
        for (int i = 0; i < (int)(sizeof(kElbMidDense)/sizeof(kElbMidDense[0])); i++)
            [wps addObject:@{ @"x": @(kElbMidDense[i].x), @"y": @(kElbMidDense[i].y) }];
    } else if (presetIdx >= 0 && presetIdx < g_levelPatrolPresetCount) {
        const ROLLevelPatrolPreset &pr = g_levelPatrolPresets[presetIdx];
        for (int i = 0; i < pr.pointCount; i++) {
            [wps addObject:@{ @"x": @(pr.points[i].x), @"y": @(pr.points[i].y) }];
        }
    }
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

// Nạp sẵn toàn bộ lộ trình chuẩn Lv 1–400 (V2: ưu tiên bãi quái nhỏ đông quái ở Lv thấp!) cho cả 6 Class (DK, DW, ELF, MG, DL, SUM)
// - Mỗi lộ trình chuẩn gắn nhãn is_builtin=@YES ([Auto]), vẫn sửa tay bình thường được (sửa xong tự chuyển [Thủ công]).
// - Khi nâng cấp lên V2: chỉ thay thế các lộ trình [Auto] cũ chưa sửa, GIỮ NGUYÊN 100% lộ trình [Thủ công] và tự cắt/tránh trùng level!
static void rolSeedDefaultClassRoutesIfNeeded(NSMutableArray<NSDictionary *> *routes) {
    static BOOL s_didSeedMemoryCheck = NO;
    if (s_didSeedMemoryCheck) return;
    if (![routes isKindOfClass:[NSMutableArray class]]) return;
    ROLSettings *cfgLock = [ROLSettings shared];
    @synchronized(cfgLock) {
        if (s_didSeedMemoryCheck) return;
        s_didSeedMemoryCheck = YES;

        NSUserDefaults *defaults = [NSUserDefaults standardUserDefaults];
        static const TileCoord kLorSmallSeed[] = {
            {148, 108}, {155, 106}, {162, 112}, {164, 122}, {162, 134},
            {157, 142}, {146, 103}, {136, 103}, {126, 106}, {154, 118}
        };
        static const TileCoord kNorSmallSeed[] = {
            {155, 118}, {152, 108}, {155, 96}, {164, 84}, {176, 82}, {188, 84},
            {204, 92}, {208, 106}, {206, 122}, {196, 136}, {178, 138}, {162, 138}
        };
        static const TileCoord kElbSmallSeed[] = {
            {52, 192}, {60, 186}, {68, 180}, {72, 170}, {62, 168}, {52, 174}, {46, 184}, {58, 196}
        };
        static const TileCoord kElbMidSeed[] = {
            {52, 165}, {62, 155}, {65, 140}, {76, 148}, {72, 168}, {58, 178},
            {44, 156}, {50, 138}, {70, 126}, {86, 136}, {94, 118}, {108, 92}
        };

        struct BuiltinBandSpec {
            int minLv;
            int maxLv;
            int mapId;
            const char *mapName;
            const char *tag;
            int presetIdx; // -10:LorSmall, -11:NorSmall, -12:ElbSmall, -13:ElbMid, >=0:g_levelPatrolPresets
        };

        bool anyAdded = false;
        for (int ci = 0; ci < kRolRouteClassOptionCount; ci++) {
            NSString *clsCode = [NSString stringWithUTF8String:kRolRouteClassOptions[ci].code];
            NSString *seedKeyV2 = [NSString stringWithFormat:@"ROL_SeededBuiltinRoutesV2_%@", clsCode];
            if ([defaults boolForKey:seedKeyV2]) continue;

            // Gỡ các lộ trình [Auto] V1 cũ của class này để thay bằng V2 (ưu tiên bãi quái nhỏ đông quái ở Lv thấp), GIỮ NGUYÊN 100% lộ trình [Thủ công]!
            for (NSInteger rIdx = (NSInteger)routes.count - 1; rIdx >= 0; rIdx--) {
                NSDictionary *ex = routes[rIdx];
                if (![ex isKindOfClass:[NSDictionary class]]) continue;
                if ([rolRouteClassCodeFromDict(ex) isEqualToString:clsCode] && rolIsBuiltinAutoRoute(ex)) {
                    [routes removeObjectAtIndex:rIdx];
                    anyAdded = true;
                }
            }

            // Đánh dấu các mốc level đã được bao phủ bởi lộ trình [Thủ công] của class này -> tuyệt đối không tạo chồng lấn!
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
                {   1,  12, isElf ? 3 : (isSum ? 51 : 0),
                    isElf ? "Noria (Quái nhỏ)" : (isSum ? "Elbeland 1 (Quái nhỏ)" : "Lorencia (Quái nhỏ)"),
                    isElf ? "nor_small" : (isSum ? "elb_small" : "lor_small"),
                    isElf ? -11 : (isSum ? -12 : -10) },
                {  13,  24, isElf ? 3 : (isSum ? 51 : 0),
                    isElf ? "Noria" : (isSum ? "Elbeland 1" : "Lorencia"),
                    isElf ? "nor_mid" : (isSum ? "elb_mid" : "lor_mid"),
                    isElf ? 0 : (isSum ? -13 : 1) },
                {  25,  39,  2, "Devias 1", "d1",   14 },
                {  40,  59,  2, "Devias 2", "d2",   15 },
                {  60,  94,  2, isRanged ? "Devias 4" : "Devias 3", isRanged ? "d4" : "d3", isRanged ? 3 : 2 },
                {  95, 119,  2, "Devias 3", "d34",  16 },
                { 120, 159,  7, "Atlans 1", "atl1",  4 },
                { 160, 194,  7, "Atlans 2", "atl2",  7 },
                { 195, 229,  7, "Atlans 3", "atl3",  9 },
                { 230, 279,  8, "Tarkan 1", "tk1",  10 },
                { 280, 319, 33, "Aida",     "aida", 12 },
                { 320, 400, 10, "Icarus",   "ica",  13 },
            };

            for (int bi = 0; bi < 12; bi++) {
                const BuiltinBandSpec &b = bands[bi];
                NSMutableArray *wps = [NSMutableArray array];
                if (b.presetIdx == -10) {
                    for (int k = 0; k < (int)(sizeof(kLorSmallSeed)/sizeof(kLorSmallSeed[0])); k++)
                        [wps addObject:@{ @"x": @(kLorSmallSeed[k].x), @"y": @(kLorSmallSeed[k].y) }];
                } else if (b.presetIdx == -11) {
                    for (int k = 0; k < (int)(sizeof(kNorSmallSeed)/sizeof(kNorSmallSeed[0])); k++)
                        [wps addObject:@{ @"x": @(kNorSmallSeed[k].x), @"y": @(kNorSmallSeed[k].y) }];
                } else if (b.presetIdx == -12) {
                    for (int k = 0; k < (int)(sizeof(kElbSmallSeed)/sizeof(kElbSmallSeed[0])); k++)
                        [wps addObject:@{ @"x": @(kElbSmallSeed[k].x), @"y": @(kElbSmallSeed[k].y) }];
                } else if (b.presetIdx == -13) {
                    for (int k = 0; k < (int)(sizeof(kElbMidSeed)/sizeof(kElbMidSeed[0])); k++)
                        [wps addObject:@{ @"x": @(kElbMidSeed[k].x), @"y": @(kElbMidSeed[k].y) }];
                } else if (b.presetIdx >= 0 && b.presetIdx < g_levelPatrolPresetCount) {
                    const ROLLevelPatrolPreset &pr = g_levelPatrolPresets[b.presetIdx];
                    for (int k = 0; k < pr.pointCount; k++) {
                        [wps addObject:@{ @"x": @(pr.points[k].x), @"y": @(pr.points[k].y) }];
                    }
                }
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
                    anyAdded = true;
                }
            }
            [defaults setBool:YES forKey:seedKeyV2];
        }

        if (anyAdded) {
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
            [defaults synchronize];
            savePersistentCustomRoutes(routes);
            ROL_Log(@"[ROLAuto Route] 🗺️ Đã nạp bộ lộ trình [Auto] V2 (ưu tiên bãi quái nhỏ đông quái ở Lv thấp) cho 6 Class!");
        }
    }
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
            // Ưu tiên 1: Lộ trình người dùng tự vẽ khớp Class + Level
            targetRoute = rolFindMatchingSavedRouteForLevel(cfg, (int)cfg.heroLevel);
            // Ưu tiên 2: Lộ trình chuẩn tích hợp sẵn theo Class + Level (Lv 1 -> 150+ cho mọi Class!)
            if (!targetRoute) {
                targetRoute = rolBuildDefaultClassRouteForLevel(cfg, (int)cfg.heroLevel);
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
    if (rolCaptureAndCacheWalkGrid(bootstrap, mapId, outGrid)) {
        return true;
    }
    NSData *d = [NSData dataWithContentsOfFile:rolMapGridCachePath(mapId)];
    if (d && d.length == 128 * 128) {
        memcpy(outGrid, d.bytes, 128 * 128);
        return true;
    }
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
@interface ROLRouteMapCanvasView : UIView {
    uint8_t _walkGrid[128 * 128];
    BOOL _hasWalkGrid;
}
@property (nonatomic, assign) int mapId;
@property (nonatomic, strong) UIImage *terrainImage;
@property (nonatomic, strong) NSMutableArray<NSDictionary *> *pins; // @{@"x":@(x), @"y":@(y)}
@property (nonatomic, assign) TileCoord heroCoord;
@property (nonatomic, assign) BOOL heroOnThisMap;
@property (nonatomic, copy) void (^onPinsChanged)(NSString *lastActionMsg);
- (void)reloadMapData;
@end

@implementation ROLRouteMapCanvasView

- (instancetype)initWithFrame:(CGRect)frame {
    self = [super initWithFrame:frame];
    if (self) {
        self.backgroundColor = [UIColor colorWithRed:0.06 green:0.09 blue:0.14 alpha:1.0];
        self.layer.cornerRadius = 6.0;
        self.layer.borderWidth = 1.5;
        self.layer.borderColor = [UIColor colorWithRed:0.25 green:0.55 blue:0.85 alpha:0.9].CGColor;
        self.clipsToBounds = YES;
        self.pins = [NSMutableArray array];
        UITapGestureRecognizer *tap = [[UITapGestureRecognizer alloc] initWithTarget:self action:@selector(handleMapTap:)];
        [self addGestureRecognizer:tap];
    }
    return self;
}

- (CGRect)mapPlotRect {
    CGFloat padL = 22.0, padR = 10.0, padT = 16.0, padB = 18.0;
    CGFloat availW = MAX(40.0, self.bounds.size.width - padL - padR);
    CGFloat availH = MAX(40.0, self.bounds.size.height - padT - padB);
    CGFloat side = MIN(availW, availH);
    CGFloat ox = padL + (availW - side) * 0.5;
    CGFloat oy = padT + (availH - side) * 0.5;
    return CGRectMake(ox, oy, side, side);
}

// Game tile (tx: 0..255 Tây->Đông, ty: 0..255 Nam->Bắc) -> UIView point
- (CGPoint)tileToViewPointX:(int)tx y:(int)ty {
    CGRect r = [self mapPlotRect];
    CGFloat px = r.origin.x + ((CGFloat)tx / 255.0) * r.size.width;
    CGFloat py = r.origin.y + (1.0 - (CGFloat)ty / 255.0) * r.size.height;
    return CGPointMake(px, py);
}

// UIView point -> Game tile (tx: 1..254 Tây->Đông, ty: 1..254 Nam->Bắc)
- (TileCoord)viewPointToTile:(CGPoint)pt {
    CGRect r = [self mapPlotRect];
    double nx = (pt.x - r.origin.x) / MAX(1.0, r.size.width);
    double ny = 1.0 - ((pt.y - r.origin.y) / MAX(1.0, r.size.height));
    int tx = (int)lround(nx * 255.0);
    int ty = (int)lround(ny * 255.0);
    if (tx < 1) tx = 1; if (tx > 254) tx = 254;
    if (ty < 1) ty = 1; if (ty > 254) ty = 254;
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
    self.heroOnThisMap = (curMap == reqM);
    if (self.heroOnThisMap && g_bootstrapInstance) {
        self.heroCoord = getHeroCurrentCoord(g_bootstrapInstance);
    } else {
        self.heroCoord = (TileCoord){ 0, 0 };
    }
    _hasWalkGrid = rolLoadWalkGridForMap(g_bootstrapInstance, reqM, _walkGrid) ? YES : NO;
    self.terrainImage = _hasWalkGrid ? rolBuildTerrainImageFromGrid(_walkGrid, reqM) : nil;
    [self setNeedsDisplay];
}

- (void)handleMapTap:(UITapGestureRecognizer *)gr {
    CGPoint pt = [gr locationInView:self];
    CGRect r = [self mapPlotRect];
    if (!CGRectContainsPoint(CGRectInset(r, -8, -8), pt)) return;

    // Nếu chạm gần 1 điểm đã ghim (<= 13pt) -> xóa điểm đó để dễ sửa nhầm
    NSInteger hitIdx = -1;
    CGFloat bestHitD = 13.5;
    for (NSInteger i = (NSInteger)self.pins.count - 1; i >= 0; i--) {
        NSDictionary *p = self.pins[i];
        CGPoint pp = [self tileToViewPointX:[p[@"x"] intValue] y:[p[@"y"] intValue]];
        CGFloat d = hypot(pt.x - pp.x, pt.y - pp.y);
        if (d < bestHitD) {
            bestHitD = d;
            hitIdx = i;
        }
    }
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
    TileCoord finalTile = [self snapTileToWalkGrid:rawTile];
    [self.pins addObject:@{ @"x": @(finalTile.x), @"y": @(finalTile.y) }];
    [self setNeedsDisplay];
    if (self.onPinsChanged) {
        self.onPinsChanged([NSString stringWithFormat:@"📌 Đã ghim #%lu: (%d, %d)",
                            (unsigned long)self.pins.count, finalTile.x, finalTile.y]);
    }
}

- (void)drawRect:(CGRect)rect {
    CGContextRef ctx = UIGraphicsGetCurrentContext();
    if (!ctx) return;

    CGRect r = [self mapPlotRect];
    int reqM = (self.mapId == 30) ? 51 : self.mapId;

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

    // 3. Vẽ lưới tọa độ 32 ô (trùng 100% X trái->phải, Y dưới->trên)
    [[UIColor colorWithWhite:1.0 alpha:0.15] setStroke];
    CGContextSetLineWidth(ctx, 0.5);
    NSDictionary *tickAttr = @{
        NSFontAttributeName: [UIFont monospacedDigitSystemFontOfSize:7.0 weight:UIFontWeightMedium],
        NSForegroundColorAttributeName: [UIColor colorWithWhite:0.78 alpha:1.0]
    };
    for (int t = 0; t <= 256; t += 32) {
        int ct = (t > 255) ? 255 : t;
        CGPoint pxBot = [self tileToViewPointX:ct y:0];
        CGPoint pxTop = [self tileToViewPointX:ct y:255];
        CGContextMoveToPoint(ctx, pxBot.x, r.origin.y);
        CGContextAddLineToPoint(ctx, pxBot.x, CGRectGetMaxY(r));

        CGPoint pyLeft = [self tileToViewPointX:0 y:ct];
        CGContextMoveToPoint(ctx, r.origin.x, pyLeft.y);
        CGContextAddLineToPoint(ctx, CGRectGetMaxX(r), pyLeft.y);

        if (t % 64 == 0 || ct == 255) {
            NSString *xs = [NSString stringWithFormat:@"%d", ct];
            [xs drawAtPoint:CGPointMake(pxBot.x - 7, CGRectGetMaxY(r) + 2) withAttributes:tickAttr];
            NSString *ys = [NSString stringWithFormat:@"%d", ct];
            [ys drawAtPoint:CGPointMake(2, pyLeft.y - 4.5) withAttributes:tickAttr];
        }
    }
    CGContextStrokePath(ctx);

    // Viền khung bản đồ + Nhãn hướng Bắc/Nam/Tây/Đông & chiều trục X/Y
    [[UIColor colorWithRed:0.35 green:0.65 blue:0.95 alpha:0.85] setStroke];
    CGContextSetLineWidth(ctx, 1.0);
    CGContextStrokeRect(ctx, r);

    NSDictionary *axisAttr = @{
        NSFontAttributeName: [UIFont boldSystemFontOfSize:7.5],
        NSForegroundColorAttributeName: [UIColor colorWithRed:0.55 green:0.90 blue:1.0 alpha:1.0]
    };
    NSString *topAxis = [NSString stringWithFormat:@"▲ BẮC (Y=255)  |  %@  |  X: 0→255 ▶", rolRouteMapBaseName(reqM)];
    [topAxis drawAtPoint:CGPointMake(r.origin.x + 2, 3) withAttributes:axisAttr];

    // 4. Vẽ các điểm bãi quái tham khảo (chấm xanh lục mờ từ presets) giúp dễ định hướng ngay cả khi chưa qua map
    [[UIColor colorWithRed:0.35 green:0.95 blue:0.55 alpha:0.35] setFill];
    for (int p = 0; p < g_levelPatrolPresetCount; p++) {
        NSString *pMap = [NSString stringWithUTF8String:g_levelPatrolPresets[p].mapName];
        int pMid = getMapIndexFromName(pMap);
        if (pMid == 30) pMid = 51;
        if (pMid != reqM) continue;
        for (int k = 0; k < g_levelPatrolPresets[p].pointCount; k++) {
            TileCoord wp = g_levelPatrolPresets[p].points[k];
            CGPoint pt = [self tileToViewPointX:wp.x y:wp.y];
            CGContextFillEllipseInRect(ctx, CGRectMake(pt.x - 2.0, pt.y - 2.0, 4.0, 4.0));
        }
    }

    // 5. Vẽ các cổng Warp của map (vàng kim) + NPC quan trọng (Amy / Lala / Alex / Herald)
    NSDictionary *gateAttr = @{
        NSFontAttributeName: [UIFont boldSystemFontOfSize:7.5],
        NSForegroundColorAttributeName: [UIColor colorWithRed:1.0 green:0.88 blue:0.30 alpha:1.0]
    };
    for (int g = 0; g < kRolRouteWarpGateCount; g++) {
        if (kRolRouteWarpGates[g].mapId != reqM) continue;
        TileCoord gp = kRolRouteWarpGates[g].landing;
        CGPoint pt = [self tileToViewPointX:gp.x y:gp.y];
        [[UIColor colorWithRed:1.0 green:0.82 blue:0.15 alpha:1.0] setFill];
        CGContextFillEllipseInRect(ctx, CGRectMake(pt.x - 4.0, pt.y - 4.0, 8.0, 8.0));
        [[UIColor blackColor] setStroke];
        CGContextSetLineWidth(ctx, 1.0);
        CGContextStrokeEllipseInRect(ctx, CGRectMake(pt.x - 4.0, pt.y - 4.0, 8.0, 8.0));

        NSString *gLbl = [NSString stringWithFormat:@"%s(%d,%d)", kRolRouteWarpGates[g].shortTag, gp.x, gp.y];
        CGFloat lx = MIN(CGRectGetMaxX(r) - 52, MAX(r.origin.x + 2, pt.x + 5));
        CGFloat ly = MIN(CGRectGetMaxY(r) - 11, MAX(r.origin.y + 2, pt.y - 6));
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
            CGPoint pt = [self tileToViewPointX:[self.pins[i][@"x"] intValue] y:[self.pins[i][@"y"] intValue]];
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
        int px = [self.pins[i][@"x"] intValue];
        int py = [self.pins[i][@"y"] intValue];
        CGPoint pt = [self tileToViewPointX:px y:py];
        [[UIColor colorWithRed:0.92 green:0.18 blue:0.22 alpha:0.95] setFill];
        CGContextFillEllipseInRect(ctx, CGRectMake(pt.x - 6.5, pt.y - 6.5, 13.0, 13.0));
        [[UIColor whiteColor] setStroke];
        CGContextSetLineWidth(ctx, 1.2);
        CGContextStrokeEllipseInRect(ctx, CGRectMake(pt.x - 6.5, pt.y - 6.5, 13.0, 13.0));

        NSString *numStr = [NSString stringWithFormat:@"%lu", (unsigned long)(i + 1)];
        CGSize sz = [numStr sizeWithAttributes:pinNumAttr];
        [numStr drawAtPoint:CGPointMake(pt.x - sz.width * 0.5, pt.y - sz.height * 0.5) withAttributes:pinNumAttr];
    }
}
@end

// ==============================================================================
// MODAL MỞ BẢN ĐỒ & GHIM ĐIỂM LỘ TRÌNH (ROLRouteMapPickerView)
// ==============================================================================
@interface ROLRouteMapPickerView : UIView
@property (nonatomic, assign) int mapId;
@property (nonatomic, assign) int minLevel;
@property (nonatomic, assign) int maxLevel;
@property (nonatomic, strong) ROLRouteMapCanvasView *canvas;
@property (nonatomic, strong) UILabel *lblTitle;
@property (nonatomic, strong) UILabel *lblWarpInfo;
@property (nonatomic, strong) UILabel *lblLastAction;
@property (nonatomic, strong) UITextView *tvPins;
@property (nonatomic, copy) void (^onSavePins)(NSArray<NSDictionary *> *savedPins);
+ (void)presentForMapId:(int)mapId
               minLevel:(int)minLv
               maxLevel:(int)maxLv
            initialPins:(NSArray<NSDictionary *> *)initialPins
                 onSave:(void (^)(NSArray<NSDictionary *> *savedPins))onSave;
@end

@implementation ROLRouteMapPickerView

+ (void)presentForMapId:(int)mapId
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
    _lblTitle.text = [NSString stringWithFormat:@"🗺️ %@ | Lv %d–%d", rolRouteMapBaseName(self.mapId), self.minLevel, self.maxLevel];
    [card addSubview:_lblTitle];
    y += 28;

    _lblWarpInfo = [[UILabel alloc] initWithFrame:CGRectMake(sx, y, swIn, 26)];
    _lblWarpInfo.font = [UIFont systemFontOfSize:8.5 weight:UIFontWeightSemibold];
    _lblWarpInfo.textColor = [UIColor colorWithRed:1.0 green:0.88 blue:0.35 alpha:1.0];
    _lblWarpInfo.numberOfLines = 2;
    [card addSubview:_lblWarpInfo];
    y += 28;

    _lblLastAction = [[UILabel alloc] initWithFrame:CGRectMake(sx, y, swIn, 16)];
    _lblLastAction.font = [UIFont systemFontOfSize:8.0 weight:UIFontWeightMedium];
    _lblLastAction.textColor = [UIColor colorWithRed:0.45 green:0.95 blue:0.65 alpha:1.0];
    _lblLastAction.text = @"Chạm bản đồ để ghim (chạm điểm để bỏ)";
    [card addSubview:_lblLastAction];
    y += 18;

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
    btnPinHere.frame = CGRectMake(sx, y, swIn, 23);
    btnPinHere.backgroundColor = [UIColor colorWithRed:0.12 green:0.55 blue:0.32 alpha:1.0];
    btnPinHere.layer.cornerRadius = 5.0;
    [btnPinHere setTitle:@"📍 Ghim chỗ đang đứng" forState:UIControlStateNormal];
    [btnPinHere setTitleColor:[UIColor whiteColor] forState:UIControlStateNormal];
    btnPinHere.titleLabel.font = [UIFont boldSystemFontOfSize:8.5];
    [btnPinHere addTarget:self action:@selector(pinCurrentPosTapped) forControlEvents:UIControlEventTouchUpInside];
    [card addSubview:btnPinHere];
    y += 27;

    CGFloat halfW = floor((swIn - 4.0) * 0.5);
    UIButton *btnUndo = [UIButton buttonWithType:UIButtonTypeSystem];
    btnUndo.frame = CGRectMake(sx, y, halfW, 23);
    btnUndo.backgroundColor = [UIColor colorWithRed:0.82 green:0.48 blue:0.12 alpha:1.0];
    btnUndo.layer.cornerRadius = 5.0;
    [btnUndo setTitle:@"↩️ Hoàn tác" forState:UIControlStateNormal];
    [btnUndo setTitleColor:[UIColor whiteColor] forState:UIControlStateNormal];
    btnUndo.titleLabel.font = [UIFont boldSystemFontOfSize:8.5];
    [btnUndo addTarget:self action:@selector(undoTapped) forControlEvents:UIControlEventTouchUpInside];
    [card addSubview:btnUndo];

    UIButton *btnClear = [UIButton buttonWithType:UIButtonTypeSystem];
    btnClear.frame = CGRectMake(sx + halfW + 4.0, y, swIn - halfW - 4.0, 23);
    btnClear.backgroundColor = [UIColor colorWithRed:0.75 green:0.22 blue:0.22 alpha:1.0];
    btnClear.layer.cornerRadius = 5.0;
    [btnClear setTitle:@"🗑️ Xóa hết" forState:UIControlStateNormal];
    [btnClear setTitleColor:[UIColor whiteColor] forState:UIControlStateNormal];
    btnClear.titleLabel.font = [UIFont boldSystemFontOfSize:8.5];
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
    rolResolveBestWarpForWaypoints(self.mapId, _canvas.pins, NULL, &gateName, &gatePt, NULL, NULL, NULL);
    _lblWarpInfo.text = [NSString stringWithFormat:@"⚡ Cổng warp gần nhất:\n%@ (%d, %d) | %lu điểm",
                         gateName ?: rolRouteMapBaseName(self.mapId), gatePt.x, gatePt.y, (unsigned long)_canvas.pins.count];

    if (_canvas.pins.count == 0) {
        _tvPins.text = @"Chưa ghim điểm nào.\nChạm lên bản đồ bên trái để ghim tọa độ (X, Y) muốn nhân vật di chuyển tới!";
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
