#!/bin/bash
# reg.sh OUT: renders every effect (defaults, every orange step, sweeps), Back and width with the current source into OUT
set -e
cd "$(dirname "$0")/../.."   # tapetricks/
SDK=../sdk/hundekraft-3.3.1/hundekraft-3.3.1-source/ext/kennel/synth_sdk
O=${1:?}; rm -rf "${O:?}"; mkdir -p $O/d $O/k $O/s $O/b $O/w
for t in render_fx render_back render_width; do
  cc -std=gnu99 -DOP1_HOST -O2 -I test/mock/harness -I test/mock -I $SDK -I chopunch test/$t.c -o $O/$t -lm
done
$O/render_fx $O/d > /dev/null
KN_ALL=1 $O/render_fx $O/k > /dev/null
SWEEP=1 $O/render_fx $O/s > /dev/null
cp $O/d/dry.wav $O/b/; cp $O/d/dry.wav $O/w/
$O/render_back $O/b > /dev/null
$O/render_width $O/w > /dev/null
