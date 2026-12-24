#!/bin/sh
# Installs ChaparLink (C++ and Python) on Raspberry Pi, Jetson, Debian, Ubuntu.
set -e
sudo apt-get update
sudo apt-get install -y git cmake g++ python3
dir=$(mktemp -d)
git clone --depth 1 https://github.com/IRP-Team/ChaparLink.git "$dir"
cmake -S "$dir" -B "$dir/build"
cmake --build "$dir/build"
sudo cmake --build "$dir/build" --target install
# Python: into the system python3, so a plain "import chaparlink" works
site=$(python3 -c "import sysconfig; print(sysconfig.get_paths()['purelib'])")
sudo mkdir -p "$site"
sudo install -m 644 "$dir/python/chaparlink.py" "$site/chaparlink.py"
printf '#!/bin/sh\nexec python3 -m chaparlink "$@"\n' | sudo tee /usr/local/bin/chaparlink-monitor >/dev/null
sudo chmod +x /usr/local/bin/chaparlink-monitor
sudo rm -rf "$dir"
sudo usermod -aG dialout "${SUDO_USER:-$(id -un)}" || true
python3 -c "import chaparlink; print('ChaparLink', chaparlink.__version__, 'installed')"
echo "Log out and in once (serial permission). Monitor: chaparlink-monitor"
