#!/bin/sh
# Installs the C++ library and the Python module on Raspberry Pi, Jetson, Debian, Ubuntu.
set -e
sudo apt-get update
sudo apt-get install -y git cmake g++ python3-venv
dir=$(mktemp -d)
git clone --depth 1 https://github.com/IRP-team/ChaparLink.git "$dir"
cmake -S "$dir" -B "$dir/build"
cmake --build "$dir/build"
sudo cmake --build "$dir/build" --target install
python3 -m venv "$HOME/.chaparlink"
"$HOME/.chaparlink/bin/pip" install "$dir/python"
rm -rf "$dir"
echo "Done. Python: $HOME/.chaparlink/bin/python   Monitor: $HOME/.chaparlink/bin/chaparlink-monitor"
