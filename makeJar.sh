#!/bin/bash

echo "Compiling to jar..."
javac -cp Ludii-1.3.14.jar AM.java
mv AM.class bk/
jar cf AM.jar bk/AM.class
echo "Successfully compiled."
