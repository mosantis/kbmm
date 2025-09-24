#!/bin/bash

echo "Building kbmap keycode discovery utility..."

# Compile Swift utility
swiftc -o kbmap-discover KeycodeDiscovery.swift -framework CoreGraphics -framework Foundation

if [ $? -eq 0 ]; then
    echo "✓ Build successful: kbmap-discover"
    echo ""
    echo "Usage:"
    echo "  ./kbmap-discover    # Start interactive keycode discovery"
    echo ""
    echo "Note: This utility requires Accessibility permissions:"
    echo "System Settings > Privacy & Security > Accessibility"
else
    echo "✗ Build failed"
    exit 1
fi