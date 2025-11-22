#!/bin/bash

fichiergen=`ls -l *.png | cut -c47- | cut -d'.' -f1`

for f in $fichiergen
do
    rm -f $f
    touch $f
    ./main $f.png $f
done