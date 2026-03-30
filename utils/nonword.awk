{ if ($0 != last) {print count, last; count = 0; last = $0;} else {count++; last = $0;}}
