# kbmap Makefile

BUILD_DIR = build
BINARY_NAME = kbmap
CONFIG_DIR = /usr/local/etc/kbmap
LAUNCH_AGENT = /Library/LaunchAgents/com.kbmap.agent.plist
LAUNCH_DAEMON = /Library/LaunchDaemons/com.kbmap.daemon.plist

.PHONY: all build clean install uninstall start stop status help tools start-user stop-user

all: build tools

build:
	@echo "Building kbmap..."
	@mkdir -p $(BUILD_DIR)
	@cd $(BUILD_DIR) && cmake .. && make
	@echo "Build completed: $(BUILD_DIR)/$(BINARY_NAME)"

tools:
	@echo "Building discovery tools..."
	@cd tools && chmod +x build.sh && ./build.sh

clean:
	@echo "Cleaning build directory..."
	@rm -rf $(BUILD_DIR)
	@rm -f tools/kbmap-discover

install: build tools
	@echo "Installing kbmap (requires sudo)..."
	@if [ "$$(id -u)" -ne 0 ]; then \
		echo "Please run 'sudo make install'"; \
		exit 1; \
	fi
	@echo "Stopping any running services..."
	@launchctl bootout system /Library/LaunchDaemons/com.kbmap.daemon.plist 2>/dev/null || \
	 launchctl unload /Library/LaunchDaemons/com.kbmap.daemon.plist 2>/dev/null || true
	@echo "Note: User agent will be stopped automatically on install"
	@mkdir -p $(CONFIG_DIR)
	@mkdir -p /usr/local/bin
	@echo "Creating secure log directory..."
	@mkdir -p /var/log/kbmap
	@chmod 755 /var/log/kbmap
	@chown root:wheel /var/log/kbmap
	@echo "Setting up log file permissions..."
	@touch /var/log/kbmap/daemon.log
	@chmod 640 /var/log/kbmap/daemon.log
	@chown root:wheel /var/log/kbmap/daemon.log
	@touch /var/log/kbmap/agent.log
	@chmod 666 /var/log/kbmap/agent.log
	@chown root:wheel /var/log/kbmap/agent.log
	@# Skipping legacy kbmap binary - using hybrid daemon+agent architecture
	@cp $(BUILD_DIR)/kbmap-daemon /usr/local/bin/
	@chmod +x /usr/local/bin/kbmap-daemon
	@chown root:wheel /usr/local/bin/kbmap-daemon
	@cp $(BUILD_DIR)/kbmap-agent /usr/local/bin/
	@chmod +x /usr/local/bin/kbmap-agent
	@chown root:wheel /usr/local/bin/kbmap-agent

	@echo
	@if [ -n "$(KBMAP_DEVELOPER_IDENTITY)" ]; then \
		echo "Signing with developer identity \"$(KBMAP_DEVELOPER_IDENTITY)\"..."; \
		codesign --force --deep --sign "$(KBMAP_DEVELOPER_IDENTITY)" --entitlements config/entitlements.plist /usr/local/bin/kbmap-daemon; \
		codesign --force --deep --sign "$(KBMAP_DEVELOPER_IDENTITY)" --entitlements config/entitlements.plist /usr/local/bin/kbmap-agent; \
	else \
		echo "Signing with self-signed certificate..."; \
		codesign --force --deep --sign - /usr/local/bin/kbmap-daemon; \
		codesign --force --deep --sign - /usr/local/bin/kbmap-agent; \
	fi
	@codesign --verify --verbose /usr/local/bin/kbmap-daemon && echo "✓ kbmap-daemon signed"
	@codesign --verify --verbose /usr/local/bin/kbmap-agent && echo "✓ kbmap-agent signed"

	@echo
	@echo "Refreshing Accessibility permissions automatically..."
	@echo "Terminal must have \"Full Disk Access Permissions\""
	@# Remove existing entries from TCC database
	@sqlite3 /Library/Application\ Support/com.apple.TCC/TCC.db \
		"DELETE FROM access WHERE client='/usr/local/bin/kbmap-agent' AND service='kTCCServiceAccessibility';" 2>/dev/null || true
	@sqlite3 /Library/Application\ Support/com.apple.TCC/TCC.db \
		"DELETE FROM access WHERE client='/usr/local/bin/kbmap-daemon' AND service='kTCCServiceAccessibility';" 2>/dev/null || true
	@# Add fresh entries with permissions granted
	@sqlite3 /Library/Application\ Support/com.apple.TCC/TCC.db \
		"INSERT OR REPLACE INTO access (service, client, client_type, auth_value, auth_reason, auth_version, csreq, policy_id, indirect_object_identifier_type, indirect_object_identifier, indirect_object_code_identity, flags, last_modified) VALUES ('kTCCServiceAccessibility', '/usr/local/bin/kbmap-agent', 0, 2, 3, 1, NULL, NULL, NULL, NULL, NULL, 0, $(shell date +%s));" 2>/dev/null || true
	@sqlite3 /Library/Application\ Support/com.apple.TCC/TCC.db \
		"INSERT OR REPLACE INTO access (service, client, client_type, auth_value, auth_reason, auth_version, csreq, policy_id, indirect_object_identifier_type, indirect_object_identifier, indirect_object_code_identity, flags, last_modified) VALUES ('kTCCServiceAccessibility', '/usr/local/bin/kbmap-daemon', 0, 2, 3, 1, NULL, NULL, NULL, NULL, NULL, 0, $(shell date +%s));" 2>/dev/null || true

	@echo
	@AGENT_GRANTED=$$(sqlite3 /Library/Application\ Support/com.apple.TCC/TCC.db \
		"SELECT auth_value FROM access WHERE client='/usr/local/bin/kbmap-agent' AND service='kTCCServiceAccessibility';" 2>/dev/null || echo "0"); \
	DAEMON_GRANTED=$$(sqlite3 /Library/Application\ Support/com.apple.TCC/TCC.db \
		"SELECT auth_value FROM access WHERE client='/usr/local/bin/kbmap-daemon' AND service='kTCCServiceAccessibility';" 2>/dev/null || echo "0"); \
	if [ "$$AGENT_GRANTED" = "2" ] && [ "$$DAEMON_GRANTED" = "2" ]; then \
		echo "✓ Accessibility permissions automatically granted"; \
		echo "Ready to run: make start"; \
	else \
		echo "[WARNING] Automatic permission granting failed or incomplete"; \
		echo "Please manually grant Accessibility permissions:"; \
		echo ""; \
		echo "1. Open System Settings > Privacy & Security > Accessibility"; \
		echo "2. Click '+' button and add: /usr/local/bin/kbmap-agent"; \
		echo "3. Click '+' button and add: /usr/local/bin/kbmap-daemon"; \
		echo "4. Ensure both toggles are ON"; \
		echo ""; \
		echo "Then run: make start"; \
	fi

	@cp config/keymap.json $(CONFIG_DIR)/
	@chmod 644 $(CONFIG_DIR)/keymap.json
	@if [ -f tools/kbmap-discover ]; then \
		cp tools/kbmap-discover /usr/local/bin/; \
		chmod +x /usr/local/bin/kbmap-discover; \
		chown root:wheel /usr/local/bin/kbmap-discover; \
	fi
	@cp config/com.kbmap.agent.plist $(LAUNCH_AGENT)
	@chmod 644 $(LAUNCH_AGENT)
	@chown root:wheel $(LAUNCH_AGENT)
	@cp config/com.kbmap.daemon.plist $(LAUNCH_DAEMON)
	@chmod 644 $(LAUNCH_DAEMON)
	@chown root:wheel $(LAUNCH_DAEMON)
	@echo "Installation completed"
	@echo "Configuration file: $(CONFIG_DIR)/keymap.json"
	@echo "Utilities:"
	@echo "  kbmap-discover - keycode discovery tool"
	@echo "Run 'make start' to start the service"

uninstall:
	@echo "Uninstalling kbmap (requires sudo)..."
	@if [ "$$(id -u)" -ne 0 ]; then \
		echo "Please run 'sudo make uninstall'"; \
		exit 1; \
	fi
	@make stop 2>/dev/null || true
	@# Legacy kbmap binary no longer installed
	@rm -f /usr/local/bin/kbmap-discover
	@rm -rf $(CONFIG_DIR)
	@rm -f $(LAUNCH_AGENT)
	@rm -f $(LAUNCH_DAEMON)  # Clean up old daemon if it exists
	@rm -f ~/Library/LaunchAgents/com.kbmap.agent.plist 2>/dev/null || true
	@echo "Uninstallation completed"

start:
	@echo "Starting kbmap hybrid service (daemon + agent)..."
	@echo "Starting system daemon..."
	@sudo launchctl bootstrap system /Library/LaunchDaemons/com.kbmap.daemon.plist 2>/dev/null || \
	 sudo launchctl load /Library/LaunchDaemons/com.kbmap.daemon.plist 2>/dev/null || true
	@echo "Starting user agent..."
	@mkdir -p ~/Library/LaunchAgents
	@cp config/com.kbmap.agent.plist ~/Library/LaunchAgents/
	@launchctl load ~/Library/LaunchAgents/com.kbmap.agent.plist
	@echo "Hybrid service started"
	@echo "Daemon log: /var/log/kbmap/daemon.log (secure)"
	@echo "Agent log: /var/log/kbmap/agent.log (secure)"

stop:
	@echo "Stopping kbmap hybrid service..."
	@echo "Stopping user agent..."
	@# Try multiple agent paths and methods
	@launchctl bootout gui/$$(id -u) ~/Library/LaunchAgents/com.kbmap.agent.plist 2>/dev/null || true
	@launchctl unload ~/Library/LaunchAgents/com.kbmap.agent.plist 2>/dev/null || true
	@launchctl remove com.kbmap.agent 2>/dev/null || true
	@# Kill any lingering agent processes
	@pkill -f "kbmap-agent" 2>/dev/null || true
	@echo "Stopping system daemon..."
	@# Try multiple daemon stop methods
	@sudo launchctl bootout system /Library/LaunchDaemons/com.kbmap.daemon.plist 2>/dev/null || true
	@sudo launchctl unload /Library/LaunchDaemons/com.kbmap.daemon.plist 2>/dev/null || true
	@sudo launchctl remove com.kbmap.daemon 2>/dev/null || true
	@# Kill any lingering daemon processes
	@sudo pkill -f "kbmap-daemon" 2>/dev/null || true
	@# Wait a moment for processes to terminate
	@sleep 1
	@# Verify services are stopped
	@echo "Verifying services stopped..."
	@if ps aux | grep -E "[k]bmap-(agent|daemon)" | grep -v grep >/dev/null; then \
		echo "[WARNING] Some kbmap processes may still be running:"; \
		ps aux | grep -E "[k]bmap-(agent|daemon)" | grep -v grep || true; \
		echo "You may need to manually kill these processes."; \
	else \
		echo "✓ All kbmap services stopped"; \
	fi

status:
	@echo "kbmap service status:"
	@echo ""
	@echo "User Agent (kbmap-agent):"
	@if launchctl list | grep -q com.kbmap.agent; then \
		echo "  Status: Running"; \
		launchctl list | grep com.kbmap.agent; \
	else \
		echo "  Status: Not running"; \
	fi
	@echo ""
	@echo "System Daemon (kbmap-daemon):"
	@if ps aux | grep "[/]usr/local/bin/kbmap-daemon" | grep -v grep >/dev/null; then \
		echo "  Status: Running"; \
		ps aux | grep "[/]usr/local/bin/kbmap-daemon" | grep -v grep | awk '{print "  PID:", $$2, "User:", $$1}'; \
	else \
		echo "  Status: Not running"; \
	fi
	@echo ""
	@echo "Accessibility Permissions:"
	AGENT_GRANTED=$(sqlite3 /Library/Application\ Support/com.apple.TCC/TCC.db \
		"SELECT auth_value FROM access WHERE client='/usr/local/bin/kbmap-agent' AND service='kTCCServiceAccessibility';" 2>/dev/null || echo "0");
	DAEMON_GRANTED=$(sqlite3 /Library/Application\ Support/com.apple.TCC/TCC.db \
		"SELECT auth_value FROM access WHERE client='/usr/local/bin/kbmap-daemon' AND service='kTCCServiceAccessibility';" 2>/dev/null || echo "0");

		@echo "DAEMON_GRANTED: $DAEMON_GRANTED"
		@echo "AGENT_GRANTED:  $AGENT_GRANTED"


	if [ "$$AGENT_GRANTED" = "2" ] && [ "$$DAEMON_GRANTED" = "2" ]; then \
		echo "  Status: ✓ Granted (both agent and daemon)"; \
	else \
		echo "  Status: ✗ Not granted or needs refresh"; \
		echo "    Agent permission: $$AGENT_GRANTED (need: 2)"; \
		echo "    Daemon permission: $$DAEMON_GRANTED (need: 2)"; \
		echo "  Fix: System Settings > Privacy & Security > Accessibility"; \
		echo "       Add: /usr/local/bin/kbmap-agent"; \
		echo "       Add: /usr/local/bin/kbmap-daemon"; \
	fi

start-user:
	@echo "Starting kbmap as user service..."
	@mkdir -p ~/Library/LaunchAgents
	@cp config/com.kbmap.agent.plist ~/Library/LaunchAgents/
	@launchctl load ~/Library/LaunchAgents/com.kbmap.agent.plist
	@echo "User service started"
	@echo "If this fails, check System Settings > Privacy & Security > Accessibility"

stop-user:
	@echo "Stopping kbmap user service..."
	@# Try multiple methods to stop user agent
	@launchctl bootout gui/$$(id -u) ~/Library/LaunchAgents/com.kbmap.agent.plist 2>/dev/null || true
	@launchctl unload ~/Library/LaunchAgents/com.kbmap.agent.plist 2>/dev/null || true
	@launchctl remove com.kbmap.agent 2>/dev/null || true
	@pkill -f "kbmap-agent" 2>/dev/null || true
	@sleep 0.5
	@if ps aux | grep -E "[k]bmap-agent" | grep -v grep >/dev/null; then \
		echo "[WARNING] kbmap-agent may still be running"; \
	else \
		echo "✓ User service stopped"; \
	fi

restart: stop start

help:
	@echo "kbmap Build System"
	@echo ""
	@echo "Available targets:"
	@echo "  all         - Build application and tools (default)"
	@echo "  build       - Build the application"
	@echo "  tools       - Build keycode discovery utility"
	@echo "  clean       - Clean build directory"
	@echo "  install     - Install the application (requires sudo)"
	@echo "  uninstall   - Remove the application (requires sudo)"
	@echo "  start       - Start system-wide service (requires sudo)"
	@echo "  stop        - Stop system-wide service (requires sudo)"
	@echo "  start-user  - Start user-level service (no sudo required)"
	@echo "  stop-user   - Stop user-level service"
	@echo "  restart     - Restart system service (requires sudo)"
	@echo "  status      - Show service status and permissions"
	@echo "  help        - Show this help message"
	@echo ""
	@echo "Configuration file:"
	@echo "  $(CONFIG_DIR)/keymap.json"
	@echo ""
	@echo "Utilities:"
	@echo "  kbmap-discover       # Keycode discovery tool"
	@echo ""
	@echo "Example usage:"
	@echo "  make clean all       # Clean build and rebuild everything"
	@echo "  sudo make install    # Install system-wide (auto-stops services)"
	@echo "  make status          # Check service status and permissions"
	@echo "  make start           # Start hybrid service (recommended)"
	@echo "  kbmap-discover       # Discover keyboard keycodes"
	@echo ""
	@echo "Service options:"
	@echo "  make start           # Hybrid service (daemon + agent) - default"
	@echo "  make stop            # Stop hybrid service"
	@echo "  make start-user      # User service only (no sudo, limited functionality)"
