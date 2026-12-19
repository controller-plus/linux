"""Bundle the X11 client tools (xdotool, xprop) and their non-system libraries at build time.

They are taken from an old distribution's userland, in a container, never from the build
machine itself. A binary copied from a new system needs that system's glibc and does not
start on older ones: tools copied from Ubuntu 24.04 need glibc 2.38 and fail on
Ubuntu 22.04 and Debian 12.
"""
import os,platform,re,shutil,subprocess
from pathlib import Path

IMAGE='ubuntu:20.04'      # glibc 2.31: the bundled tools run on this release and every newer one
NEWEST_GLIBC=(2,31)       # the build stops if a bundled file asks for anything newer

# Runs as root inside the container; /out is the folder the build reads afterwards.
COLLECT=r'''
set -eu
export DEBIAN_FRONTEND=noninteractive
apt-get update -qq >/dev/null
apt-get install -y -qq --no-install-recommends xdotool x11-utils >/dev/null
mkdir -p /out/lib
: > /tmp/owners
keep() {
  cp -L "$1" "$2"
  real=$(readlink -f "$1")
  for candidate in "$real" "$1" "${real#/usr}" "/usr$1"; do
    owner=$(dpkg-query -S "$candidate" 2>/dev/null | head -n 1 | cut -d: -f1) || owner=
    if [ -n "$owner" ]; then echo "$owner" >> /tmp/owners; return 0; fi
  done
  echo "No licence owner for bundled file: $1" >&2
  exit 1
}
for name in xdotool xprop; do
  tool=$(command -v "$name")
  keep "$tool" "/out/$name"
  ldd "$tool" > /tmp/deps
  if grep -q 'not found' /tmp/deps; then cat /tmp/deps >&2; exit 1; fi
  awk '$2 == "=>" && $3 ~ /^\// { print $1, $3 }' /tmp/deps > /tmp/libs
  while read -r soname file; do
    # glibc and the ELF loader are part of the target OS, as for Node itself.
    case "$soname" in libc.so*|libm.so*|libpthread.so*|libdl.so*|librt.so*) continue ;; esac
    keep "$file" "/out/lib/$soname"
  done < /tmp/libs
done
sort -u /tmp/owners | while read -r owner; do
  if [ -f "/usr/share/doc/$owner/copyright" ]; then printf '%s\n' "$owner"; cat "/usr/share/doc/$owner/copyright"; printf '\n\n'; fi
done > /out/LICENSES.txt
[ -s /out/LICENSES.txt ]
chmod -R a+rwX /out
'''

def newest_glibc(files):
 """The newest glibc symbol version that any of these files asks for."""
 newest=(0,0)
 for file in files:
  for major,minor in re.findall(rb'GLIBC_(\d+)\.(\d+)',Path(file).read_bytes()):newest=max(newest,(int(major),int(minor)))
 return newest

def bundle_tools(root,build,target):
 arch='arm64' if platform.machine().lower() in ('aarch64','arm64') else 'x64'
 given=os.environ.get('CONTROLLER_PLUS_LINUX_TOOLS_DIR')
 source=Path(given) if given else build/'linux-tools'
 if not given:
  if platform.system()!='Linux' or target!='linux-'+arch:
   raise RuntimeError('Build on the target Linux architecture, or provide CONTROLLER_PLUS_LINUX_TOOLS_DIR from its native build.')
  if source.exists():shutil.rmtree(source)
  source.mkdir(parents=True)
  subprocess.run(['docker','run','--rm','-v',str(source.resolve())+':/out',os.environ.get('CONTROLLER_PLUS_LINUX_TOOLS_IMAGE',IMAGE),'sh','-c',COLLECT],check=True)
 for name in ['xdotool','xprop','LICENSES.txt']:
  if not (source/name).is_file():raise RuntimeError('Incomplete bundled Linux tools: '+name)
 files=sorted(file for file in source.rglob('*') if file.is_file())
 newest=newest_glibc(files)
 if newest>NEWEST_GLIBC:raise RuntimeError('The bundled Linux tools need glibc %d.%d, but must run on glibc %d.%d.'%(newest+NEWEST_GLIBC))
 return {'native/linux-tools/'+str(file.relative_to(source)):str(file) for file in files}
