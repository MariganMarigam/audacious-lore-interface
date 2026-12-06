#!/usr/bin/env bash
# Remove the audacious-lore-interface package.
set -euo pipefail

sudo apt remove -y audacious-lore-interface

echo "Removed. Audacious will fall back to the stock Qt interface."
