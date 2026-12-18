# Standalone ROL Proxy Rootless Package Builder (NO in-game tweak injection)
PACKAGE_ID := com.blue.rolproxy
VERSION := 1.0.0
DEB_OUT := ../test-builds/$(PACKAGE_ID)_$(VERSION)_iphoneos-arm64.deb

.PHONY: all package clean

all: package

package:
	@echo "==> Biên dịch ROLProxy.app và rol_sysproxy (arm64 iOS 15+)..."
	@cd ../rol_control && bash ./build.sh
	@rm -rf /tmp/rolproxy_stage
	@mkdir -p /tmp/rolproxy_stage/DEBIAN \
	          /tmp/rolproxy_stage/var/jb/Applications/ROLProxy.app \
	          /tmp/rolproxy_stage/var/jb/usr/bin \
	          /tmp/rolproxy_stage/var/jb/Library/LaunchDaemons \
	          ../test-builds
	@cp -f control /tmp/rolproxy_stage/DEBIAN/control
	@cp -f layout/DEBIAN/postinst layout/DEBIAN/prerm layout/DEBIAN/postrm /tmp/rolproxy_stage/DEBIAN/
	@chmod 0755 /tmp/rolproxy_stage/DEBIAN/postinst /tmp/rolproxy_stage/DEBIAN/prerm /tmp/rolproxy_stage/DEBIAN/postrm
	@cp -a ../rol_control/build/ROLProxy.app/. /tmp/rolproxy_stage/var/jb/Applications/ROLProxy.app/
	@cp -f ../rol_control/build/rol_sysproxy /tmp/rolproxy_stage/var/jb/usr/bin/rol_sysproxy
	@cp -f ../rol_control/com.blue.rolsysproxy.plist /tmp/rolproxy_stage/var/jb/Library/LaunchDaemons/com.blue.rolsysproxy.plist
	@find /tmp/rolproxy_stage -name '.DS_Store' -delete
	@chmod 0755 /tmp/rolproxy_stage/var/jb/Applications/ROLProxy.app/ROLProxy /tmp/rolproxy_stage/var/jb/usr/bin/rol_sysproxy
	@chmod 0644 /tmp/rolproxy_stage/var/jb/Library/LaunchDaemons/com.blue.rolsysproxy.plist /tmp/rolproxy_stage/var/jb/Applications/ROLProxy.app/Info.plist
	@/usr/local/bin/dpkg-deb -Zgzip --root-owner-group -b /tmp/rolproxy_stage "$(DEB_OUT)"
	@rm -rf /tmp/rolproxy_stage
	@echo "==> Đã đóng gói thành công: $(DEB_OUT)"

clean:
	@rm -rf ../rol_control/build /tmp/rolproxy_stage
