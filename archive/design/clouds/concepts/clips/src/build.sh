#!/bin/sh
# build.sh <clone of github.com/mqtthiqs/parasites at 32fa66f> <build folder outside the repo>
set -e
here=$(cd "$(dirname "$0")" && pwd); P=$1; O=$2; U=$here/../../../../../plugins/third_party/eurorack; mkdir -p "$O"
one() { # name, root of clouds/, stmlib comes from stock for both
  g++ -O2 -DTEST -w -I"$2" -I"$U" "$here/host.cc" "$2"/clouds/dsp/granular_processor.cc "$2"/clouds/dsp/correlator.cc \
    "$2"/clouds/dsp/mu_law.cc "$2"/clouds/dsp/pvoc/*.cc "$2"/clouds/resources.cc "$U"/stmlib/utils/random.cc \
    "$U"/stmlib/dsp/units.cc "$U"/stmlib/dsp/atan.cc -o "$O/$1"; }
one stock "$U"; one para "$P"
