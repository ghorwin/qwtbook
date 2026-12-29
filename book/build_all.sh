#!/bin/bash

cd de &&
./build.sh &&
cd - &&
cd en &&
./build.sh &&
cd -

