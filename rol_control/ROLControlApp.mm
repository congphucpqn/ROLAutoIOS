// ==============================================================================
// ROLProxy.app - Standalone External Native iOS SOCKS5 Proxy App
// - Pure external system-wide Wi-Fi SOCKS5/HTTP Proxy (via rol_sysproxy daemon)
// - ZERO in-game tweak injection, ZERO auto-play hooks
// - Features:
//     1. Toggle Proxy ON (System-Wide w/ LAN bypass) / OFF
//     2. SOCKS5 Config (Host, Port, User, Pass) + Quick Paste (host:port:u:p)
//     3. Automatic Backup Proxy Failover + Real-time Proxy Health Banner
//     4. Live Direct IP vs Proxy IP Checker
//     5. Quick Launch Realm of Legends
// ==============================================================================

#import <UIKit/UIKit.h>
#import <ifaddrs.h>
#import <arpa/inet.h>
#import <sys/socket.h>
#import <sys/stat.h>
#import <netinet/in.h>
#import <netdb.h>
#import <unistd.h>
#import <objc/runtime.h>
#import <objc/message.h>
#import <dlfcn.h>

static NSString *const kTmpProxyPath    = @"/private/var/tmp/rol_proxy_settings.json";
static NSString *const kPrefProxyPath   = @"/var/mobile/Library/Preferences/rol_proxy_settings.json";
static NSString *const kSysStatusPath   = @"/private/var/tmp/rol_sysproxy_status.json";
static NSString *const kProxyHealthPath = @"/private/var/tmp/rol_proxy_health.json";

static NSString *findGameDataContainerPath() {
    NSString *base = @"/var/mobile/Containers/Data/Application";
    NSFileManager *fm = [NSFileManager defaultManager];
    NSArray *dirs = [fm contentsOfDirectoryAtPath:base error:nil];
    if (!dirs) return nil;
    for (NSString *uuid in dirs) {
        NSString *metaPath = [base stringByAppendingPathComponent:[uuid stringByAppendingPathComponent:@".com.apple.mobile_container_manager.metadata.plist"]];
        if ([fm fileExistsAtPath:metaPath]) {
            NSDictionary *dict = [NSDictionary dictionaryWithContentsOfFile:metaPath];
            if (dict && [dict[@"MCMMetadataIdentifier"] isEqualToString:@"app.realmoflegends.game"]) {
                return [base stringByAppendingPathComponent:uuid];
            }
        }
    }
    return nil;
}

static BOOL clearAllGameData(int *outRemovedItems) {
    int removed = 0;
    int (*sys_func)(const char *) = (int (*)(const char *))dlsym(RTLD_DEFAULT, "system");
    if (sys_func) {
        sys_func("killall -9 RealmofLegends 2>/dev/null");
        usleep(200000);
    }

    NSString *container = findGameDataContainerPath();
    NSFileManager *fm = [NSFileManager defaultManager];
    if (container) {
        NSArray *subDirs = @[
            @"Documents",
            @"Library/Caches",
            @"Library/WebKit",
            @"Library/Cookies",
            @"Library/HTTPStorages",
            @"Library/SplashBoard",
            @"Library/Saved Application State",
            @"Library/Preferences",
            @"tmp"
        ];
        for (NSString *sub in subDirs) {
            NSString *target = [container stringByAppendingPathComponent:sub];
            NSArray *items = [fm contentsOfDirectoryAtPath:target error:nil];
            for (NSString *item in items) {
                NSString *p = [target stringByAppendingPathComponent:item];
                if ([fm removeItemAtPath:p error:nil]) {
                    removed++;
                }
            }
        }
    }

    // Dọn các file tạm cũ của game (giữ nguyên cấu hình Proxy ở rol_proxy_settings.json)
    NSArray *staleTmp = @[
        @"/private/var/tmp/rol_in_game",
        @"/private/var/tmp/rol_heartbeat",
        @"/private/var/tmp/rol_debug.log",
        @"/private/var/tmp/rol_live_stats.json"
    ];
    for (NSString *tp in staleTmp) {
        [fm removeItemAtPath:tp error:nil];
    }

    if (outRemovedItems) *outRemovedItems = removed;
    return (container != nil);
}

static NSString *getDeviceLanIp() {
    NSString *ip = @"Chưa có Wi-Fi";
    struct ifaddrs *ifas = NULL;
    if (getifaddrs(&ifas) == 0) {
        for (struct ifaddrs *ifa = ifas; ifa != NULL; ifa = ifa->ifa_next) {
            if (!ifa->ifa_addr || ifa->ifa_addr->sa_family != AF_INET) continue;
            if (strcmp(ifa->ifa_name, "en0") == 0) {
                char buf[INET_ADDRSTRLEN] = {0};
                struct sockaddr_in *sin = (struct sockaddr_in *)ifa->ifa_addr;
                if (inet_ntop(AF_INET, &sin->sin_addr, buf, sizeof(buf))) {
                    ip = [NSString stringWithUTF8String:buf];
                    break;
                }
            }
        }
        freeifaddrs(ifas);
    }
    return ip;
}

static bool sendAllFd(int fd, const void *buf, size_t len) {
    const uint8_t *p = (const uint8_t *)buf;
    size_t sent = 0;
    while (sent < len) {
        ssize_t n = send(fd, p + sent, len - sent, 0);
        if (n <= 0) return false;
        sent += (size_t)n;
    }
    return true;
}

static bool recvExactFd(int fd, void *buf, size_t len) {
    uint8_t *p = (uint8_t *)buf;
    size_t got = 0;
    while (got < len) {
        ssize_t n = recv(fd, p + got, len - got, 0);
        if (n <= 0) return false;
        got += (size_t)n;
    }
    return true;
}

static bool resolveDnsFallback(const char *domain, struct in_addr *outAddr) {
    if (!domain || !domain[0] || !outAddr) return false;
    if (inet_pton(AF_INET, domain, outAddr) == 1) return true;

    uint8_t packet[512];
    memset(packet, 0, sizeof(packet));
    packet[0] = 0xAA; packet[1] = 0xBB;
    packet[2] = 0x01; packet[3] = 0x00;
    packet[4] = 0x00; packet[5] = 0x01;

    int idx = 12;
    const char *p = domain;
    while (*p) {
        const char *dot = strchr(p, '.');
        size_t len = dot ? (size_t)(dot - p) : strlen(p);
        if (len > 63 || idx + len + 1 >= 500) return false;
        packet[idx++] = (uint8_t)len;
        memcpy(packet + idx, p, len);
        idx += len;
        if (!dot) break;
        p = dot + 1;
    }
    packet[idx++] = 0x00;
    packet[idx++] = 0x00; packet[idx++] = 0x01; // QTYPE A
    packet[idx++] = 0x00; packet[idx++] = 0x01; // QCLASS IN
    size_t qlen = idx;

    const char *dnsServers[] = { "8.8.8.8", "1.1.1.1", "192.168.31.1" };
    for (int s = 0; s < 3; s++) {
        int fd = socket(AF_INET, SOCK_DGRAM, 0);
        if (fd < 0) continue;
        struct timeval tv = { 2, 0 };
        setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));
        setsockopt(fd, SOL_SOCKET, SO_SNDTIMEO, &tv, sizeof(tv));

        struct sockaddr_in sin = {};
        sin.sin_family = AF_INET;
        sin.sin_port = htons(53);
        inet_pton(AF_INET, dnsServers[s], &sin.sin_addr);

        if (sendto(fd, packet, qlen, 0, (struct sockaddr *)&sin, sizeof(sin)) > 0) {
            uint8_t resp[512];
            ssize_t n = recv(fd, resp, sizeof(resp), 0);
            if (n > 12 && resp[0] == 0xAA && resp[1] == 0xBB && (resp[3] & 0x0F) == 0) {
                int rIdx = (int)qlen;
                int ancount = (resp[6] << 8) | resp[7];
                for (int a = 0; a < ancount && rIdx < n; a++) {
                    if ((resp[rIdx] & 0xC0) == 0xC0) {
                        rIdx += 2;
                    } else {
                        while (rIdx < n && resp[rIdx] != 0) rIdx += (resp[rIdx] + 1);
                        rIdx++;
                    }
                    if (rIdx + 10 > n) break;
                    uint16_t type = (resp[rIdx] << 8) | resp[rIdx + 1];
                    uint16_t rdlen = (resp[rIdx + 8] << 8) | resp[rIdx + 9];
                    rIdx += 10;
                    if (type == 1 && rdlen == 4 && rIdx + 4 <= n) {
                        memcpy(outAddr, resp + rIdx, 4);
                        close(fd);
                        return true;
                    }
                    rIdx += rdlen;
                }
            }
        }
        close(fd);
    }
    return false;
}

static void sanitizeAndSplitProxy(NSString *raw, NSString **outHost, int *outPort, NSString **outUser, NSString **outPass) {
    if (!raw) return;
    NSString *t = [raw stringByTrimmingCharactersInSet:[NSCharacterSet whitespaceAndNewlineCharacterSet]];
    if ([t.lowercaseString hasPrefix:@"socks5://"]) t = [t substringFromIndex:9];
    else if ([t.lowercaseString hasPrefix:@"http://"]) t = [t substringFromIndex:7];

    if ([t containsString:@"@"]) {
        NSArray *atParts = [t componentsSeparatedByString:@"@"];
        if (atParts.count == 2) {
            NSArray *up = [atParts[0] componentsSeparatedByString:@":"];
            NSArray *hp = [atParts[1] componentsSeparatedByString:@":"];
            if (hp.count >= 1 && outHost) *outHost = hp[0];
            if (hp.count >= 2 && outPort) *outPort = [hp[1] intValue];
            if (up.count >= 1 && outUser) *outUser = up[0];
            if (up.count >= 2 && outPass) *outPass = up[1];
            return;
        }
    }

    NSArray *parts = [t componentsSeparatedByString:@":"];
    if (parts.count >= 2) {
        if (outHost) *outHost = parts[0];
        if (outPort) *outPort = [parts[1] intValue];
        if (parts.count >= 3 && outUser) *outUser = parts[2];
        if (parts.count >= 4 && outPass) *outPass = parts[3];
    } else if (parts.count == 1) {
        if (outHost) *outHost = parts[0];
    }
}

static NSString *fetchDirectPublicIp() {
    struct addrinfo hints = {}, *res = NULL;
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_STREAM;
    if (getaddrinfo("api.ipify.org", "80", &hints, &res) != 0 || !res) {
        struct in_addr fbAddr;
        if (!resolveDnsFallback("api.ipify.org", &fbAddr)) return @"Lỗi DNS";
        char fbIp[INET_ADDRSTRLEN];
        inet_ntop(AF_INET, &fbAddr, fbIp, sizeof(fbIp));
        if (getaddrinfo(fbIp, "80", &hints, &res) != 0 || !res) return @"Lỗi DNS";
    }
    int fd = socket(res->ai_family, res->ai_socktype, res->ai_protocol);
    if (fd < 0) { freeaddrinfo(res); return @"Lỗi socket"; }
    struct timeval tv = { 6, 0 };
    setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));
    setsockopt(fd, SOL_SOCKET, SO_SNDTIMEO, &tv, sizeof(tv));
    int one = 1; setsockopt(fd, SOL_SOCKET, SO_NOSIGPIPE, &one, sizeof(one));
    if (connect(fd, res->ai_addr, res->ai_addrlen) != 0) {
        close(fd); freeaddrinfo(res); return @"Không kết nối";
    }
    freeaddrinfo(res);
    const char *req = "GET / HTTP/1.1\r\nHost: api.ipify.org\r\nConnection: close\r\n\r\n";
    sendAllFd(fd, req, strlen(req));
    char buf[1024] = {0};
    ssize_t n = recv(fd, buf, sizeof(buf) - 1, 0);
    close(fd);
    if (n <= 0) return @"Timeout";
    char *body = strstr(buf, "\r\n\r\n");
    if (!body) return @"Lỗi phản hồi";
    NSString *ip = [[NSString stringWithUTF8String:body + 4] stringByTrimmingCharactersInSet:[NSCharacterSet whitespaceAndNewlineCharacterSet]];
    return ip.length > 0 ? ip : @"N/A";
}

static NSString *fetchSocks5PublicIp(NSString *inHost, int inPort, NSString *inUser, NSString *inPass) {
    NSString *host = inHost;
    int port = inPort;
    NSString *user = inUser;
    NSString *pass = inPass;
    sanitizeAndSplitProxy(inHost, &host, &port, &user, &pass);

    if (host.length == 0 || port <= 0) return @"Chưa cấu hình";
    struct addrinfo hints = {}, *res = NULL;
    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;
    char pStr[16]; snprintf(pStr, sizeof(pStr), "%d", port);
    if (getaddrinfo(host.UTF8String, pStr, &hints, &res) != 0 || !res) {
        struct in_addr fbAddr;
        if (!resolveDnsFallback(host.UTF8String, &fbAddr)) return @"Sai Host Proxy";
        char fbIp[INET_ADDRSTRLEN];
        inet_ntop(AF_INET, &fbAddr, fbIp, sizeof(fbIp));
        if (getaddrinfo(fbIp, pStr, &hints, &res) != 0 || !res) return @"Sai Host Proxy";
    }
    int fd = socket(res->ai_family, res->ai_socktype, res->ai_protocol);
    if (fd < 0) { freeaddrinfo(res); return @"Lỗi socket"; }
    struct timeval tv = { 8, 0 };
    setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));
    setsockopt(fd, SOL_SOCKET, SO_SNDTIMEO, &tv, sizeof(tv));
    int one = 1; setsockopt(fd, SOL_SOCKET, SO_NOSIGPIPE, &one, sizeof(one));
    if (connect(fd, res->ai_addr, res->ai_addrlen) != 0) {
        close(fd); freeaddrinfo(res); return @"Proxy không phản hồi";
    }
    freeaddrinfo(res);

    bool hasAuth = (user.length > 0);
    uint8_t greet[4] = { 0x05, (uint8_t)(hasAuth ? 2 : 1), 0x00, 0x02 };
    uint8_t gRep[2] = {0};
    if (!sendAllFd(fd, greet, hasAuth ? 4 : 3) || !recvExactFd(fd, gRep, 2) || gRep[0] != 0x05) {
        close(fd); return @"Lỗi SOCKS5";
    }
    if (gRep[1] == 0x02) {
        const char *u = user.UTF8String ?: "";
        const char *p = pass.UTF8String ?: "";
        uint8_t ul = (uint8_t)MIN(strlen(u), (size_t)255);
        uint8_t pl = (uint8_t)MIN(strlen(p), (size_t)255);
        uint8_t ab[520]; size_t idx = 0;
        ab[idx++] = 0x01; ab[idx++] = ul; memcpy(ab+idx, u, ul); idx += ul;
        ab[idx++] = pl; memcpy(ab+idx, p, pl); idx += pl;
        uint8_t aRep[2] = {0};
        if (!sendAllFd(fd, ab, idx) || !recvExactFd(fd, aRep, 2) || aRep[1] != 0x00) {
            close(fd); return @"Sai User/Pass Proxy";
        }
    } else if (gRep[1] != 0x00) {
        close(fd); return @"Proxy từ chối";
    }

    const char *tgt = "api.ipify.org";
    uint8_t tlen = (uint8_t)strlen(tgt);
    uint8_t req[64]; size_t rlen = 0;
    req[rlen++] = 0x05; req[rlen++] = 0x01; req[rlen++] = 0x00; req[rlen++] = 0x03;
    req[rlen++] = tlen; memcpy(req+rlen, tgt, tlen); rlen += tlen;
    req[rlen++] = 0x00; req[rlen++] = 80;
    uint8_t rep[4] = {0};
    if (!sendAllFd(fd, req, rlen) || !recvExactFd(fd, rep, 4) || rep[1] != 0x00) {
        close(fd); return @"Proxy CONNECT lỗi";
    }
    if (rep[3] == 0x01) { uint8_t s[6]; recvExactFd(fd, s, 6); }
    else if (rep[3] == 0x03) { uint8_t l=0; recvExactFd(fd, &l, 1); uint8_t s[260]; recvExactFd(fd, s, l+2); }
    else if (rep[3] == 0x04) { uint8_t s[18]; recvExactFd(fd, s, 18); }

    const char *httpReq = "GET / HTTP/1.1\r\nHost: api.ipify.org\r\nConnection: close\r\n\r\n";
    sendAllFd(fd, httpReq, strlen(httpReq));
    char buf[1024] = {0};
    ssize_t n = recv(fd, buf, sizeof(buf) - 1, 0);
    close(fd);
    if (n <= 0) return @"Timeout";
    char *body = strstr(buf, "\r\n\r\n");
    if (!body) return @"Lỗi HTTP";
    NSString *ip = [[NSString stringWithUTF8String:body + 4] stringByTrimmingCharactersInSet:[NSCharacterSet whitespaceAndNewlineCharacterSet]];
    return ip.length > 0 ? ip : @"N/A";
}

@interface ROLProxyViewController : UIViewController <UITextFieldDelegate>
@property (nonatomic, strong) UIScrollView *scrollView;
@property (nonatomic, strong) UILabel *lblProxyHealthBanner;
@property (nonatomic, strong) UILabel *lblLanIp;
@property (nonatomic, strong) UILabel *lblSysStatus;
@property (nonatomic, strong) UILabel *lblRealIp;
@property (nonatomic, strong) UILabel *lblProxyIp;
@property (nonatomic, strong) UISegmentedControl *segMode;
@property (nonatomic, strong) UILabel *lblModeHint;
@property (nonatomic, strong) UITextField *tfHost;
@property (nonatomic, strong) UITextField *tfPort;
@property (nonatomic, strong) UITextField *tfUser;
@property (nonatomic, strong) UITextField *tfPass;
@property (nonatomic, strong) UITextField *tfBackupProxy;
@property (nonatomic, strong) UILabel *lblToast;
@property (nonatomic, strong) NSTimer *refreshTimer;
@end

@implementation ROLProxyViewController

- (UIStatusBarStyle)preferredStatusBarStyle {
    return UIStatusBarStyleLightContent;
}

- (UIColor *)bgDark { return [UIColor colorWithRed:0.06 green:0.09 blue:0.16 alpha:1.0]; }
- (UIColor *)cardBg { return [UIColor colorWithRed:0.11 green:0.15 blue:0.24 alpha:1.0]; }
- (UIColor *)accentBlue { return [UIColor colorWithRed:0.22 green:0.74 blue:0.97 alpha:1.0]; }
- (UIColor *)accentGreen { return [UIColor colorWithRed:0.13 green:0.77 blue:0.37 alpha:1.0]; }
- (UIColor *)accentAmber { return [UIColor colorWithRed:0.96 green:0.62 blue:0.04 alpha:1.0]; }

- (UIView *)makeCardWithTitle:(NSString *)title width:(CGFloat)w y:(CGFloat)y height:(CGFloat)h {
    UIView *card = [[UIView alloc] initWithFrame:CGRectMake(14, y, w - 28, h)];
    card.backgroundColor = [self cardBg];
    card.layer.cornerRadius = 14;
    card.layer.borderWidth = 1;
    card.layer.borderColor = [UIColor colorWithWhite:1.0 alpha:0.08].CGColor;

    UILabel *lbl = [[UILabel alloc] initWithFrame:CGRectMake(14, 10, w - 56, 22)];
    lbl.text = title;
    lbl.font = [UIFont boldSystemFontOfSize:14];
    lbl.textColor = [self accentBlue];
    [card addSubview:lbl];
    return card;
}

- (UITextField *)makeInput:(NSString *)placeholder frame:(CGRect)f keyboard:(UIKeyboardType)kb secure:(BOOL)sec {
    UITextField *tf = [[UITextField alloc] initWithFrame:f];
    tf.backgroundColor = [UIColor colorWithRed:0.07 green:0.10 blue:0.18 alpha:1.0];
    tf.textColor = [UIColor whiteColor];
    tf.font = [UIFont systemFontOfSize:14];
    tf.layer.cornerRadius = 8;
    tf.layer.borderWidth = 1;
    tf.layer.borderColor = [UIColor colorWithWhite:1.0 alpha:0.15].CGColor;
    tf.leftView = [[UIView alloc] initWithFrame:CGRectMake(0, 0, 10, 10)];
    tf.leftViewMode = UITextFieldViewModeAlways;
    tf.autocorrectionType = UITextAutocorrectionTypeNo;
    tf.autocapitalizationType = UITextAutocapitalizationTypeNone;
    tf.keyboardType = kb;
    tf.secureTextEntry = sec;
    tf.returnKeyType = UIReturnKeyDone;
    tf.delegate = self;
    tf.attributedPlaceholder = [[NSAttributedString alloc] initWithString:placeholder attributes:@{NSForegroundColorAttributeName: [UIColor colorWithWhite:0.55 alpha:1.0]}];
    return tf;
}

- (BOOL)textFieldShouldReturn:(UITextField *)textField {
    [textField resignFirstResponder];
    return YES;
}

- (void)viewDidLoad {
    [super viewDidLoad];
    self.view.backgroundColor = [self bgDark];

    UITapGestureRecognizer *tap = [[UITapGestureRecognizer alloc] initWithTarget:self action:@selector(dismissKeyboard)];
    tap.cancelsTouchesInView = NO;
    [self.view addGestureRecognizer:tap];

    CGFloat w = self.view.bounds.size.width;
    CGFloat h = self.view.bounds.size.height;

    self.scrollView = [[UIScrollView alloc] initWithFrame:CGRectMake(0, 0, w, h)];
    self.scrollView.autoresizingMask = UIViewAutoresizingFlexibleWidth | UIViewAutoresizingFlexibleHeight;
    self.scrollView.alwaysBounceVertical = YES;
    [self.view addSubview:self.scrollView];

    CGFloat y = 50;
    UILabel *hdr = [[UILabel alloc] initWithFrame:CGRectMake(16, y, w - 32, 30)];
    hdr.text = @"🛡️ ROL Proxy";
    hdr.font = [UIFont boldSystemFontOfSize:24];
    hdr.textColor = [UIColor whiteColor];
    [self.scrollView addSubview:hdr];
    y += 32;

    UILabel *sub = [[UILabel alloc] initWithFrame:CGRectMake(16, y, w - 32, 18)];
    sub.text = @"SOCKS5 Proxy độc lập ngoài game (không can thiệp tiến trình game)";
    sub.font = [UIFont systemFontOfSize:12];
    sub.textColor = [UIColor colorWithWhite:0.68 alpha:1.0];
    [self.scrollView addSubview:sub];
    y += 28;

    // Toast banner
    self.lblToast = [[UILabel alloc] initWithFrame:CGRectMake(14, y, w - 28, 34)];
    self.lblToast.backgroundColor = [UIColor colorWithRed:0.09 green:0.45 blue:0.25 alpha:0.95];
    self.lblToast.textColor = [UIColor whiteColor];
    self.lblToast.font = [UIFont boldSystemFontOfSize:12];
    self.lblToast.textAlignment = NSTextAlignmentCenter;
    self.lblToast.layer.cornerRadius = 8;
    self.lblToast.clipsToBounds = YES;
    self.lblToast.alpha = 0;
    [self.scrollView addSubview:self.lblToast];

    // CARD 1: Live Network & Proxy Status
    UIView *c1 = [self makeCardWithTitle:@"📡 TRẠNG THÁI MẠNG & SỨC KHỎE PROXY" width:w y:y height:174];
    CGFloat cw = c1.bounds.size.width;

    self.lblProxyHealthBanner = [[UILabel alloc] initWithFrame:CGRectMake(14, 34, cw - 28, 30)];
    self.lblProxyHealthBanner.font = [UIFont boldSystemFontOfSize:11.5];
    self.lblProxyHealthBanner.textColor = [UIColor whiteColor];
    self.lblProxyHealthBanner.backgroundColor = [UIColor colorWithRed:0.12 green:0.20 blue:0.32 alpha:1.0];
    self.lblProxyHealthBanner.textAlignment = NSTextAlignmentCenter;
    self.lblProxyHealthBanner.numberOfLines = 2;
    self.lblProxyHealthBanner.layer.cornerRadius = 7;
    self.lblProxyHealthBanner.clipsToBounds = YES;
    self.lblProxyHealthBanner.text = @"🟢 Sức khỏe Proxy: Sẵn sàng";
    [c1 addSubview:self.lblProxyHealthBanner];

    self.lblLanIp = [[UILabel alloc] initWithFrame:CGRectMake(14, 70, cw - 28, 20)];
    self.lblLanIp.font = [UIFont monospacedSystemFontOfSize:13 weight:UIFontWeightSemibold];
    self.lblLanIp.textColor = [self accentGreen];
    [c1 addSubview:self.lblLanIp];

    self.lblSysStatus = [[UILabel alloc] initWithFrame:CGRectMake(14, 92, cw - 28, 20)];
    self.lblSysStatus.font = [UIFont boldSystemFontOfSize:13];
    self.lblSysStatus.textColor = [UIColor whiteColor];
    [c1 addSubview:self.lblSysStatus];

    self.lblRealIp = [[UILabel alloc] initWithFrame:CGRectMake(14, 118, cw - 120, 18)];
    self.lblRealIp.font = [UIFont systemFontOfSize:12];
    self.lblRealIp.textColor = [UIColor colorWithWhite:0.8 alpha:1.0];
    self.lblRealIp.text = @"IP Thật: --";
    [c1 addSubview:self.lblRealIp];

    self.lblProxyIp = [[UILabel alloc] initWithFrame:CGRectMake(14, 138, cw - 120, 18)];
    self.lblProxyIp.font = [UIFont systemFontOfSize:12];
    self.lblProxyIp.textColor = [self accentAmber];
    self.lblProxyIp.text = @"IP Proxy: --";
    [c1 addSubview:self.lblProxyIp];

    UIButton *btnCheckIp = [UIButton buttonWithType:UIButtonTypeSystem];
    btnCheckIp.frame = CGRectMake(cw - 104, 120, 90, 34);
    btnCheckIp.backgroundColor = [UIColor colorWithRed:0.18 green:0.27 blue:0.42 alpha:1.0];
    [btnCheckIp setTitle:@"🔍 Kiểm IP" forState:UIControlStateNormal];
    [btnCheckIp setTitleColor:[UIColor whiteColor] forState:UIControlStateNormal];
    btnCheckIp.titleLabel.font = [UIFont boldSystemFontOfSize:12];
    btnCheckIp.layer.cornerRadius = 8;
    [btnCheckIp addTarget:self action:@selector(onCheckIps) forControlEvents:UIControlEventTouchUpInside];
    [c1 addSubview:btnCheckIp];

    [self.scrollView addSubview:c1];
    y += 186;

    // CARD 2: Proxy Mode Toggle (OFF vs System-Wide ON)
    UIView *c2 = [self makeCardWithTitle:@"🌐 BẬT / TẮT PROXY TOÀN MÁY" width:w y:y height:122];
    self.segMode = [[UISegmentedControl alloc] initWithItems:@[@"⚪ Tắt Proxy", @"🌐 Bật Proxy (Toàn máy)"]];
    self.segMode.frame = CGRectMake(12, 38, cw - 24, 34);
    if (@available(iOS 13.0, *)) {
        self.segMode.selectedSegmentTintColor = [self accentBlue];
        [self.segMode setTitleTextAttributes:@{NSForegroundColorAttributeName: [UIColor blackColor], NSFontAttributeName: [UIFont boldSystemFontOfSize:12.5]} forState:UIControlStateSelected];
        [self.segMode setTitleTextAttributes:@{NSForegroundColorAttributeName: [UIColor whiteColor], NSFontAttributeName: [UIFont systemFontOfSize:12.5]} forState:UIControlStateNormal];
    }
    [self.segMode addTarget:self action:@selector(onModeChanged:) forControlEvents:UIControlEventValueChanged];
    [c2 addSubview:self.segMode];

    self.lblModeHint = [[UILabel alloc] initWithFrame:CGRectMake(14, 78, cw - 28, 36)];
    self.lblModeHint.font = [UIFont systemFontOfSize:11.5];
    self.lblModeHint.textColor = [UIColor colorWithWhite:0.75 alpha:1.0];
    self.lblModeHint.numberOfLines = 2;
    [c2 addSubview:self.lblModeHint];

    [self.scrollView addSubview:c2];
    y += 134;

    // CARD 3: SOCKS5 Credentials + Backup Proxy Failover
    UIView *c3 = [self makeCardWithTitle:@"🔑 CẤU HÌNH SOCKS5 PROXY & DỰ PHÒNG" width:w y:y height:278];

    UIButton *btnPaste = [UIButton buttonWithType:UIButtonTypeSystem];
    btnPaste.frame = CGRectMake(cw - 144, 8, 130, 26);
    btnPaste.backgroundColor = [UIColor colorWithRed:0.20 green:0.32 blue:0.48 alpha:1.0];
    [btnPaste setTitle:@"📋 Dán host:port:u:p" forState:UIControlStateNormal];
    [btnPaste setTitleColor:[UIColor whiteColor] forState:UIControlStateNormal];
    btnPaste.titleLabel.font = [UIFont boldSystemFontOfSize:11];
    btnPaste.layer.cornerRadius = 6;
    [btnPaste addTarget:self action:@selector(onQuickPaste) forControlEvents:UIControlEventTouchUpInside];
    [c3 addSubview:btnPaste];

    self.tfHost = [self makeInput:@"Host / IP chính (vd: socks5.example.com)" frame:CGRectMake(14, 40, cw - 114, 36) keyboard:UIKeyboardTypeURL secure:NO];
    self.tfPort = [self makeInput:@"Port" frame:CGRectMake(cw - 92, 40, 78, 36) keyboard:UIKeyboardTypeNumberPad secure:NO];
    self.tfUser = [self makeInput:@"Username (để trống nếu không có)" frame:CGRectMake(14, 84, cw - 28, 36) keyboard:UIKeyboardTypeDefault secure:NO];
    self.tfPass = [self makeInput:@"Password" frame:CGRectMake(14, 128, cw - 28, 36) keyboard:UIKeyboardTypeDefault secure:NO];
    self.tfBackupProxy = [self makeInput:@"🔁 Proxy Dự Phòng: host:port:user:pass (tự đổi khi chết)" frame:CGRectMake(14, 174, cw - 28, 36) keyboard:UIKeyboardTypeURL secure:NO];
    [c3 addSubview:self.tfHost];
    [c3 addSubview:self.tfPort];
    [c3 addSubview:self.tfUser];
    [c3 addSubview:self.tfPass];
    [c3 addSubview:self.tfBackupProxy];

    UIButton *btnSave = [UIButton buttonWithType:UIButtonTypeSystem];
    btnSave.frame = CGRectMake(14, 224, cw - 28, 38);
    btnSave.backgroundColor = [self accentGreen];
    [btnSave setTitle:@"💾 LƯU & ÁP DỤNG PROXY NGAY" forState:UIControlStateNormal];
    [btnSave setTitleColor:[UIColor blackColor] forState:UIControlStateNormal];
    btnSave.titleLabel.font = [UIFont boldSystemFontOfSize:14];
    btnSave.layer.cornerRadius = 10;
    [btnSave addTarget:self action:@selector(onSaveAndApply) forControlEvents:UIControlEventTouchUpInside];
    [c3 addSubview:btnSave];

    [self.scrollView addSubview:c3];
    y += 290;

    // CARD 4: Wipe Game Data (Chuyển Acc)
    UIView *c4 = [self makeCardWithTitle:@"🗑️ WIPE DỮ LIỆU GAME (CHUYỂN ACC)" width:w y:y height:122];

    UILabel *lblWipeHint = [[UILabel alloc] initWithFrame:CGRectMake(14, 34, cw - 28, 34)];
    lblWipeHint.font = [UIFont systemFontOfSize:11.5];
    lblWipeHint.textColor = [UIColor colorWithWhite:0.75 alpha:1.0];
    lblWipeHint.numberOfLines = 2;
    lblWipeHint.text = @"Tắt game & xoá sạch Cache, WebKit, Cookies, Auth Session, Preferences của game (giữ nguyên cấu hình Proxy).";
    [c4 addSubview:lblWipeHint];

    UIButton *btnWipe = [UIButton buttonWithType:UIButtonTypeSystem];
    btnWipe.frame = CGRectMake(14, 74, cw - 28, 36);
    btnWipe.backgroundColor = [UIColor colorWithRed:0.78 green:0.20 blue:0.20 alpha:1.0];
    [btnWipe setTitle:@"⚠️ WIPE TOÀN BỘ DỮ LIỆU GAME" forState:UIControlStateNormal];
    [btnWipe setTitleColor:[UIColor whiteColor] forState:UIControlStateNormal];
    btnWipe.titleLabel.font = [UIFont boldSystemFontOfSize:13.0];
    btnWipe.layer.cornerRadius = 8;
    [btnWipe addTarget:self action:@selector(onWipeGameDataPrompt) forControlEvents:UIControlEventTouchUpInside];
    [c4 addSubview:btnWipe];

    [self.scrollView addSubview:c4];
    y += 136;

    // Quick Launch Game button (no injection, convenience launcher only)
    UIButton *btnLaunch = [UIButton buttonWithType:UIButtonTypeSystem];
    btnLaunch.frame = CGRectMake(14, y, w - 28, 44);
    btnLaunch.backgroundColor = [self accentBlue];
    [btnLaunch setTitle:@"🎮 MỞ GAME REALM OF LEGENDS" forState:UIControlStateNormal];
    [btnLaunch setTitleColor:[UIColor blackColor] forState:UIControlStateNormal];
    btnLaunch.titleLabel.font = [UIFont boldSystemFontOfSize:15];
    btnLaunch.layer.cornerRadius = 12;
    [btnLaunch addTarget:self action:@selector(onLaunchGame) forControlEvents:UIControlEventTouchUpInside];
    [self.scrollView addSubview:btnLaunch];
    y += 64;

    self.scrollView.contentSize = CGSizeMake(w, y);

    [self loadSavedSettings];
    [self refreshLiveStatus];
    self.refreshTimer = [NSTimer scheduledTimerWithTimeInterval:2.0 target:self selector:@selector(refreshLiveStatus) userInfo:nil repeats:YES];

    [[NSNotificationCenter defaultCenter] addObserver:self
                                             selector:@selector(onAppForeground)
                                                 name:UIApplicationWillEnterForegroundNotification
                                               object:nil];
}

- (void)viewWillAppear:(BOOL)animated {
    [super viewWillAppear:animated];
    [self loadSavedSettings];
    [self refreshLiveStatus];
}

- (void)onAppForeground {
    [self loadSavedSettings];
    [self refreshLiveStatus];
}

- (void)dismissKeyboard {
    [self.view endEditing:YES];
}

- (void)showToast:(NSString *)msg isError:(BOOL)isErr {
    self.lblToast.text = msg;
    self.lblToast.backgroundColor = isErr
        ? [UIColor colorWithRed:0.75 green:0.15 blue:0.15 alpha:0.95]
        : [UIColor colorWithRed:0.09 green:0.50 blue:0.26 alpha:0.95];
    [self.scrollView bringSubviewToFront:self.lblToast];
    [UIView animateWithDuration:0.2 animations:^{ self.lblToast.alpha = 1.0; }];
    dispatch_after(dispatch_time(DISPATCH_TIME_NOW, (int64_t)(2.6 * NSEC_PER_SEC)), dispatch_get_main_queue(), ^{
        [UIView animateWithDuration:0.3 animations:^{ self.lblToast.alpha = 0.0; }];
    });
}

- (void)updateModeHint {
    if (self.segMode.selectedSegmentIndex == 1) {
        self.lblModeHint.text = @"🌐 Toàn bộ lưu lượng Wi-Fi (Safari, Google Login & Game) đi qua SOCKS5 (127.0.0.1:10808), tự bỏ qua mạng LAN 192.168.*.";
    } else {
        self.lblModeHint.text = @"⚪ Tắt Proxy: Thiết bị và mọi ứng dụng dùng kết nối Wi-Fi trực tiếp.";
    }
}

- (void)loadSavedSettings {
    NSData *d = [NSData dataWithContentsOfFile:kTmpProxyPath];
    if (!d) d = [NSData dataWithContentsOfFile:kPrefProxyPath];
    if (d) {
        NSDictionary *dict = [NSJSONSerialization JSONObjectWithData:d options:0 error:nil];
        if ([dict isKindOfClass:[NSDictionary class]]) {
            BOOL en = [dict[@"enabled"] boolValue];
            NSString *scope = [dict[@"scope"] isKindOfClass:[NSString class]] ? dict[@"scope"] : (en ? @"system" : @"off");
            self.segMode.selectedSegmentIndex = (en && ![scope isEqualToString:@"off"]) ? 1 : 0;

            self.tfHost.text = [dict[@"host"] isKindOfClass:[NSString class]] ? dict[@"host"] : @"";
            int port = [dict[@"port"] intValue];
            self.tfPort.text = port > 0 ? [NSString stringWithFormat:@"%d", port] : @"";
            self.tfUser.text = [dict[@"user"] isKindOfClass:[NSString class]] ? dict[@"user"] : @"";
            self.tfPass.text = [dict[@"pass"] isKindOfClass:[NSString class]] ? dict[@"pass"] : @"";

            NSString *bHost = [dict[@"backup_host"] isKindOfClass:[NSString class]] ? dict[@"backup_host"] : @"";
            int bPort = [dict[@"backup_port"] intValue];
            NSString *bUser = [dict[@"backup_user"] isKindOfClass:[NSString class]] ? dict[@"backup_user"] : @"";
            NSString *bPass = [dict[@"backup_pass"] isKindOfClass:[NSString class]] ? dict[@"backup_pass"] : @"";
            if (bHost.length > 0 && bPort > 0) {
                self.tfBackupProxy.text = (bUser.length > 0)
                    ? [NSString stringWithFormat:@"%@:%d:%@:%@", bHost, bPort, bUser, bPass]
                    : [NSString stringWithFormat:@"%@:%d", bHost, bPort];
            } else {
                self.tfBackupProxy.text = @"";
            }
        }
    } else {
        self.segMode.selectedSegmentIndex = 0;
    }
    [self updateModeHint];
}

- (void)refreshLiveStatus {
    NSString *lan = getDeviceLanIp();
    self.lblLanIp.text = [NSString stringWithFormat:@"Wi-Fi LAN IP: %@", lan];

    NSData *stData = [NSData dataWithContentsOfFile:kSysStatusPath];
    if (stData) {
        NSDictionary *st = [NSJSONSerialization JSONObjectWithData:stData options:0 error:nil];
        if ([st isKindOfClass:[NSDictionary class]]) {
            BOOL wifiProxy = [st[@"wifi_proxy"] boolValue];
            BOOL relay = [st[@"relay_running"] boolValue];
            BOOL en = [st[@"enabled"] boolValue];
            NSString *sc = st[@"scope"] ?: @"off";
            if (en && ![sc isEqualToString:@"off"]) {
                self.lblSysStatus.text = (wifiProxy && relay)
                    ? @"Trạng thái: 🌐 ĐANG BẬT PROXY (Wi-Fi + Relay 10808)"
                    : @"Trạng thái: ⏳ Đang kích hoạt Proxy toàn máy...";
                self.lblSysStatus.textColor = (wifiProxy && relay) ? [self accentGreen] : [self accentAmber];
            } else {
                self.lblSysStatus.text = @"Trạng thái: ⚪ ĐANG TẮT PROXY";
                self.lblSysStatus.textColor = [UIColor colorWithWhite:0.75 alpha:1.0];
            }
        }
    } else {
        self.lblSysStatus.text = @"Trạng thái: Đang chờ dịch vụ rol_sysproxy...";
        self.lblSysStatus.textColor = [UIColor colorWithWhite:0.75 alpha:1.0];
    }

    NSData *hData = [NSData dataWithContentsOfFile:kProxyHealthPath];
    if (hData) {
        NSDictionary *h = [NSJSONSerialization JSONObjectWithData:hData options:0 error:nil];
        if ([h isKindOfClass:[NSDictionary class]]) {
            NSString *hst = h[@"status"] ?: @"ok";
            NSString *ah = h[@"active_host"] ?: @"";
            int ap = [h[@"active_port"] intValue];
            NSString *err = h[@"error"] ?: @"";
            long upd = [h[@"updated"] longValue];
            long age = (long)[[NSDate date] timeIntervalSince1970] - upd;
            if ([hst isEqualToString:@"dead"] && age < 600) {
                self.lblProxyHealthBanner.backgroundColor = [UIColor colorWithRed:0.75 green:0.12 blue:0.12 alpha:1.0];
                self.lblProxyHealthBanner.text = [NSString stringWithFormat:@"⛔ PROXY CHẾT (%@:%d)\n%@", ah, ap, err.length > 0 ? err : @"Kiểm tra hoặc đổi Proxy mới ngay!"];
            } else if ([hst isEqualToString:@"backup_active"]) {
                self.lblProxyHealthBanner.backgroundColor = [UIColor colorWithRed:0.72 green:0.44 blue:0.04 alpha:1.0];
                self.lblProxyHealthBanner.text = [NSString stringWithFormat:@"🔁 ĐANG CHẠY PROXY DỰ PHÒNG (%@:%d)\nProxy chính lỗi: %@", ah, ap, err];
            } else {
                self.lblProxyHealthBanner.backgroundColor = [UIColor colorWithRed:0.07 green:0.38 blue:0.20 alpha:1.0];
                self.lblProxyHealthBanner.text = (ah.length > 0 && ap > 0)
                    ? [NSString stringWithFormat:@"🟢 Proxy ổn định (%@:%d)", ah, ap]
                    : @"🟢 Proxy hoạt động tốt";
            }
        }
    } else {
        self.lblProxyHealthBanner.backgroundColor = [UIColor colorWithRed:0.12 green:0.20 blue:0.32 alpha:1.0];
        self.lblProxyHealthBanner.text = @"🟢 Sức khỏe Proxy: Sẵn sàng";
    }
}

- (void)onModeChanged:(UISegmentedControl *)seg {
    [self updateModeHint];
    [self onSaveAndApply];
}

- (void)onQuickPaste {
    NSString *clip = [UIPasteboard generalPasteboard].string;
    if (!clip || clip.length == 0) {
        [self showToast:@"Clipboard đang trống!" isError:YES];
        return;
    }
    NSString *host = @"", *user = @"", *pass = @"";
    int port = 0;
    sanitizeAndSplitProxy(clip, &host, &port, &user, &pass);
    if (host.length > 0 && port > 0) {
        self.tfHost.text = host;
        self.tfPort.text = [NSString stringWithFormat:@"%d", port];
        self.tfUser.text = user ?: @"";
        self.tfPass.text = pass ?: @"";
        [self showToast:@"✅ Đã dán & tách Proxy tự động!" isError:NO];
    } else {
        [self showToast:@"Định dạng hợp lệ: host:port:user:pass" isError:YES];
    }
}

- (void)onSaveAndApply {
    [self dismissKeyboard];
    BOOL enabled = (self.segMode.selectedSegmentIndex == 1);
    NSString *scope = enabled ? @"system" : @"off";

    NSString *rawHost = [self.tfHost.text stringByTrimmingCharactersInSet:[NSCharacterSet whitespaceAndNewlineCharacterSet]] ?: @"";
    NSString *host = rawHost;
    int port = [self.tfPort.text intValue];
    NSString *user = [self.tfUser.text stringByTrimmingCharactersInSet:[NSCharacterSet whitespaceAndNewlineCharacterSet]] ?: @"";
    NSString *pass = [self.tfPass.text stringByTrimmingCharactersInSet:[NSCharacterSet whitespaceAndNewlineCharacterSet]] ?: @"";

    sanitizeAndSplitProxy(rawHost, &host, &port, &user, &pass);
    self.tfHost.text = host;
    if (port > 0) self.tfPort.text = [NSString stringWithFormat:@"%d", port];
    if (user.length > 0) self.tfUser.text = user;
    if (pass.length > 0) self.tfPass.text = pass;

    if (enabled && (host.length == 0 || port <= 0)) {
        self.segMode.selectedSegmentIndex = 0;
        [self updateModeHint];
        [self showToast:@"⚠️ Vui lòng nhập Host và Port Proxy trước!" isError:YES];
        return;
    }

    NSString *bRaw = [self.tfBackupProxy.text stringByTrimmingCharactersInSet:[NSCharacterSet whitespaceAndNewlineCharacterSet]] ?: @"";
    NSString *bHost = @"", *bUser = @"", *bPass = @"";
    int bPort = 0;
    if (bRaw.length > 0) {
        sanitizeAndSplitProxy(bRaw, &bHost, &bPort, &bUser, &bPass);
    }

    NSDictionary *cfg = @{
        @"enabled": @(enabled),
        @"explicit": @YES,
        @"scope": scope,
        @"host": host ?: @"",
        @"port": @(port),
        @"user": user ?: @"",
        @"pass": pass ?: @"",
        @"backup_host": bHost ?: @"",
        @"backup_port": @(bPort),
        @"backup_user": bUser ?: @"",
        @"backup_pass": bPass ?: @"",
        @"updated": @((long)[[NSDate date] timeIntervalSince1970])
    };
    NSData *json = [NSJSONSerialization dataWithJSONObject:cfg options:NSJSONWritingPrettyPrinted error:nil];
    if (json) {
        [json writeToFile:kTmpProxyPath atomically:NO];
        chmod(kTmpProxyPath.UTF8String, 0666);
        [json writeToFile:kPrefProxyPath atomically:NO];
        chmod(kPrefProxyPath.UTF8String, 0666);
    }
    unlink(kProxyHealthPath.UTF8String);

    [self showToast:(enabled ? @"🌐 Đã BẬT Proxy toàn máy (giữ nguyên LAN IP)!" : @"⚪ Đã TẮT Proxy toàn máy!") isError:NO];
    dispatch_after(dispatch_time(DISPATCH_TIME_NOW, (int64_t)(1.2 * NSEC_PER_SEC)), dispatch_get_main_queue(), ^{
        [self refreshLiveStatus];
    });
}

- (void)onCheckIps {
    NSString *rawHost = [self.tfHost.text stringByTrimmingCharactersInSet:[NSCharacterSet whitespaceAndNewlineCharacterSet]] ?: @"";
    NSString *host = rawHost;
    int port = [self.tfPort.text intValue];
    NSString *user = [self.tfUser.text stringByTrimmingCharactersInSet:[NSCharacterSet whitespaceAndNewlineCharacterSet]] ?: @"";
    NSString *pass = [self.tfPass.text stringByTrimmingCharactersInSet:[NSCharacterSet whitespaceAndNewlineCharacterSet]] ?: @"";

    sanitizeAndSplitProxy(rawHost, &host, &port, &user, &pass);
    self.tfHost.text = host;
    if (port > 0) self.tfPort.text = [NSString stringWithFormat:@"%d", port];
    if (user.length > 0) self.tfUser.text = user;
    if (pass.length > 0) self.tfPass.text = pass;

    self.lblRealIp.text = @"IP Thật: Đang kiểm tra...";
    self.lblProxyIp.text = @"IP Proxy: Đang kiểm tra...";

    dispatch_async(dispatch_get_global_queue(DISPATCH_QUEUE_PRIORITY_DEFAULT, 0), ^{
        NSString *realIp = fetchDirectPublicIp();
        NSString *proxyIp = fetchSocks5PublicIp(host, port, user, pass);
        dispatch_async(dispatch_get_main_queue(), ^{
            self.lblRealIp.text = [NSString stringWithFormat:@"IP Thật: %@", realIp];
            self.lblProxyIp.text = [NSString stringWithFormat:@"IP Proxy: %@", proxyIp];
        });
    });
}

- (void)onWipeGameDataPrompt {
    UIAlertController *alert = [UIAlertController alertControllerWithTitle:@"Wipe sạch dữ liệu Game?"
                                                                   message:@"Thao tác này sẽ:\n1. Tắt game Realm of Legends\n2. Xoá toàn bộ Cache, WebKit, Cookies, HTTPStorages, Auth Session, PlayerPrefs & Documents của game\n3. Giữ nguyên cấu hình ROL Proxy."
                                                            preferredStyle:UIAlertControllerStyleAlert];
    [alert addAction:[UIAlertAction actionWithTitle:@"Huỷ" style:UIAlertActionStyleCancel handler:nil]];
    [alert addAction:[UIAlertAction actionWithTitle:@"Wipe Sạch Ngay" style:UIAlertActionStyleDestructive handler:^(UIAlertAction *action) {
        int removedCnt = 0;
        BOOL found = clearAllGameData(&removedCnt);
        if (found) {
            [self showToast:[NSString stringWithFormat:@"✅ Đã Wipe sạch dữ liệu game (%d mục) — giữ nguyên Proxy!", removedCnt] isError:NO];
        } else {
            [self showToast:@"⚠️ Không tìm thấy dữ liệu game Realm of Legends trên máy!" isError:YES];
        }
    }]];
    [self presentViewController:alert animated:YES completion:nil];
}

- (void)onLaunchGame {
    Class wsClass = objc_getClass("LSApplicationWorkspace");
    if (wsClass) {
        id ws = ((id (*)(id, SEL))objc_msgSend)(wsClass, NSSelectorFromString(@"defaultWorkspace"));
        if (ws) {
            ((BOOL (*)(id, SEL, NSString *))objc_msgSend)(ws, NSSelectorFromString(@"openApplicationWithBundleID:"), @"app.realmoflegends.game");
            return;
        }
    }
    [self showToast:@"Không mở được game tự động, hãy mở ngoài màn hình chính!" isError:YES];
}

@end

@interface ROLProxyAppDelegate : UIResponder <UIApplicationDelegate>
@property (nonatomic, strong) UIWindow *window;
@end

@implementation ROLProxyAppDelegate
- (BOOL)application:(UIApplication *)application didFinishLaunchingWithOptions:(NSDictionary *)launchOptions {
    self.window = [[UIWindow alloc] initWithFrame:[UIScreen mainScreen].bounds];
    self.window.rootViewController = [[ROLProxyViewController alloc] init];
    [self.window makeKeyAndVisible];
    return YES;
}
@end

int main(int argc, char *argv[]) {
    @autoreleasepool {
        return UIApplicationMain(argc, argv, nil, NSStringFromClass([ROLProxyAppDelegate class]));
    }
}
