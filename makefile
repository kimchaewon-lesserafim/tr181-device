include makefile.inc

NOW = $(shell date +"%Y-%m-%d(%H:%M:%S %z)")

# Extra destination directories
PKGDIR = ./output/$(MACHINE)/pkg/

define create_changelog
	@$(ECHO) "Update changelog"
	mv CHANGELOG.md CHANGELOG.md.bak
	head -n 9 CHANGELOG.md.bak > CHANGELOG.md
	$(ECHO) "" >> CHANGELOG.md
	$(ECHO) "## Release $(VERSION) - $(NOW)" >> CHANGELOG.md
	$(ECHO) "" >> CHANGELOG.md
	$(GIT) log --pretty=format:"- %s" $$($(GIT) describe --tags | grep -v "merge" | cut -d'-' -f1)..HEAD  >> CHANGELOG.md
	$(ECHO) "" >> CHANGELOG.md
	tail -n +10 CHANGELOG.md.bak >> CHANGELOG.md
	rm CHANGELOG.md.bak
endef

# targets
all:
	$(MAKE) -C src all
	$(MAKE) -C mod-debug-info/src all

clean:
	$(MAKE) -C src clean
	$(MAKE) -C test clean
	$(MAKE) -C mod-debug-info/src clean

install: all
	$(INSTALL) -D -p -m 0644 output/$(MACHINE)/$(COMPONENT).so $(DEST)/usr/lib/amx/$(COMPONENT)/$(COMPONENT).so
	$(INSTALL) -D -p -m 0644 output/$(MACHINE)/mod-debug-info.so $(DEST)/usr/lib/amx/$(COMPONENT)/modules/mod-debug-info.so
	$(INSTALL) -D -p -m 0644 odl/$(COMPONENT).odl $(DEST)/etc/amx/$(COMPONENT)/$(COMPONENT).odl
ifeq ($(CONFIG_GATEWAY),y)
	$(INSTALL) -D -p -m 0644 odl/$(COMPONENT)-map-hgw.odl $(DEST)/etc/amx/$(COMPONENT)/$(COMPONENT)_device_mapping.odl
endif
ifeq ($(CONFIG_ACCESSPOINT),y)
ifneq ($(CONFIG_GATEWAY),y)
	$(INSTALL) -D -p -m 0644 odl/$(COMPONENT)-map-ap.odl $(DEST)/etc/amx/$(COMPONENT)/$(COMPONENT)_device_mapping.odl
endif
endif
	$(INSTALL) -D -p -m 0644 odl/$(COMPONENT)_definition.odl $(DEST)/etc/amx/$(COMPONENT)/$(COMPONENT)_definition.odl
ifeq ($(CONFIG_SAH_AMX_TR181_DEVICE_OBUSPA_SUPPORT),y)
	$(INSTALL) -D -p -m 0644 odl/$(COMPONENT)_usp.odl $(DEST)/etc/amx/$(COMPONENT)/$(COMPONENT)_usp.odl
endif
ifeq ($(CONFIG_SAH_AMX_TR181_DEVICE_OBUSPA_SUPPORT),y)
	$(INSTALL) -D -p -m 0644 odl/$(COMPONENT)_localagent.odl $(DEST)/etc/amx/$(COMPONENT)/$(COMPONENT)_localagent.odl
endif
	$(INSTALL) -D -p -m 0660 acl/admin/$(COMPONENT).json $(DEST)$(ACLDIR)/admin/$(COMPONENT).json
	$(INSTALL) -D -p -m 0660 acl/cwmp/$(COMPONENT).json $(DEST)$(ACLDIR)/cwmp/$(COMPONENT).json
	$(INSTALL) -d -m 0755 $(DEST)$(BINDIR)
	ln -sfr $(DEST)$(BINDIR)/amxrt $(DEST)$(BINDIR)/$(COMPONENT)
	$(INSTALL) -D -p -m 0755 scripts/$(COMPONENT).sh $(DEST)$(INITDIR)/$(COMPONENT)

package: all
	$(INSTALL) -D -p -m 0644 output/$(MACHINE)/$(COMPONENT).so $(PKGDIR)/usr/lib/amx/$(COMPONENT)/$(COMPONENT).so
	$(INSTALL) -D -p -m 0644 output/$(MACHINE)/mod-debug-info.so $(PKGDIR)/usr/lib/amx/$(COMPONENT)/modules/mod-debug-info.so
	$(INSTALL) -D -p -m 0644 odl/$(COMPONENT).odl $(PKGDIR)/etc/amx/$(COMPONENT)/$(COMPONENT).odl
ifeq ($(CONFIG_GATEWAY),y)
	$(INSTALL) -D -p -m 0644 odl/$(COMPONENT)-map-hgw.odl $(PKGDIR)/etc/amx/$(COMPONENT)/$(COMPONENT)_device_mapping.odl
endif
ifeq ($(CONFIG_ACCESSPOINT),y)
ifneq ($(CONFIG_GATEWAY),y)
	$(INSTALL) -D -p -m 0644 odl/$(COMPONENT)-map-ap.odl $(PKGDIR)/etc/amx/$(COMPONENT)/$(COMPONENT)_device_mapping.odl
endif
endif
	$(INSTALL) -D -p -m 0644 odl/$(COMPONENT)_definition.odl $(PKGDIR)/etc/amx/$(COMPONENT)/$(COMPONENT)_definition.odl
ifeq ($(CONFIG_SAH_AMX_TR181_DEVICE_OBUSPA_SUPPORT),y)
	$(INSTALL) -D -p -m 0644 odl/$(COMPONENT)_usp.odl $(PKGDIR)/etc/amx/$(COMPONENT)/$(COMPONENT)_usp.odl
endif
ifeq ($(CONFIG_SAH_AMX_TR181_DEVICE_OBUSPA_SUPPORT),y)
	$(INSTALL) -D -p -m 0644 odl/$(COMPONENT)_localagent.odl $(PKGDIR)/etc/amx/$(COMPONENT)/$(COMPONENT)_localagent.odl
endif
	$(INSTALL) -D -p -m 0660 acl/admin/$(COMPONENT).json $(PKGDIR)$(ACLDIR)/admin/$(COMPONENT).json
	$(INSTALL) -D -p -m 0660 acl/cwmp/$(COMPONENT).json $(PKGDIR)$(ACLDIR)/cwmp/$(COMPONENT).json
	$(INSTALL) -d -m 0755 $(PKGDIR)$(BINDIR)
	ln -sfr $(PKGDIR)$(BINDIR)/amxrt $(PKGDIR)$(BINDIR)/$(COMPONENT)
	$(INSTALL) -D -p -m 0755 scripts/$(COMPONENT).sh $(PKGDIR)$(INITDIR)/$(COMPONENT)
	cd $(PKGDIR) && $(TAR) -czvf ../$(COMPONENT)-$(VERSION).tar.gz .
	cp $(PKGDIR)../$(COMPONENT)-$(VERSION).tar.gz .
	make -C packages

changelog:
	$(call create_changelog)

doc:
	$(eval ODLFILES += odl/$(COMPONENT).odl)
ifeq ($(CONFIG_GATEWAY),y)
	$(eval ODLFILES += odl/$(COMPONENT)-map-hgw.odl)
endif
ifeq ($(CONFIG_ACCESSPOINT),y)
ifneq ($(CONFIG_GATEWAY),y)
	$(eval ODLFILES += odl/$(COMPONENT)-map-ap.odl)
endif
endif
	$(eval ODLFILES += odl/$(COMPONENT)_definition.odl)
ifeq ($(CONFIG_SAH_AMX_TR181_DEVICE_OBUSPA_SUPPORT),y)
	$(eval ODLFILES += odl/$(COMPONENT)_usp.odl)
endif
ifeq ($(CONFIG_SAH_AMX_TR181_DEVICE_OBUSPA_SUPPORT),y)
	$(eval ODLFILES += odl/$(COMPONENT)_localagent.odl)
endif

	mkdir -p output/xml
	mkdir -p output/html
	mkdir -p output/confluence
	amxo-cg -Gxml,output/xml/$(COMPONENT).xml $(or $(ODLFILES), "")
	amxo-xml-to -x html -o output-dir=output/html -o title="$(COMPONENT)" -o version=$(VERSION) -o sub-title="Datamodel reference" output/xml/*.xml
	amxo-xml-to -x confluence -o output-dir=output/confluence -o title="$(COMPONENT)" -o version=$(VERSION) -o sub-title="Datamodel reference" output/xml/*.xml

test:
	$(MAKE) -C test run
	$(MAKE) -C mod-debug-info/test run
	$(MAKE) -C test coverage

.PHONY: all clean changelog install package doc test