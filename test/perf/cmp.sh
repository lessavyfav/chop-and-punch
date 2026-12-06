#!/bin/bash
# cmp.sh A B: every wav in A's d k s b w against B's
A=$1; B=$2; n=0; bad=0
for sub in d k s b w; do for f in $A/$sub/*.wav; do n=$((n+1)); g=$B/$sub/$(basename $f)
  if [ ! -f $g ]; then echo "missing $sub/$(basename $f)"; bad=$((bad+1)); elif ! cmp -s $f $g; then echo "differs $sub/$(basename $f)"; bad=$((bad+1)); fi
done; done
for sub in d k s b w; do for g in $B/$sub/*.wav; do [ -f $A/$sub/$(basename $g) ] || { echo "extra in B: $sub/$(basename $g)"; bad=$((bad+1)); }; done; done
echo "$n files, $bad differ or missing"
