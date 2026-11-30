#!/bin/bash



for file in /Users/rantisi/projects/jrlib/resources/*; do 
    if [ -f "$file" ]; then
        /bin/cp -p "$file" /Users/rantisi/projects/jvmc/resources/
        /bin/cp -p "$file" /Users/rantisi/projects/tiny-b/resources/
    fi 
done
