# 373-25-boxty

## Members
- Ash (hwa)
- Brandon (bnc)
- Drishty (dda)
- Eshean (aea)
- Fiona (fca)
- Madhi (mba)
- Tasha (tga)
- Yang (yla)

## To Use
1. Download GitHub repository
2. Add your Game Configuration files to `/resources/specs/`
3. Create a new directory for building.

        mkdir build

2. Change into the new directory.

        cd build

3. Run CMake in build directory.

        cmake ../373-25-boxty/

4. Run make inside the build directory:

        make

5. Run server:

        bin/chatserver 8080 ../373-25-boxty/webchat.html

6. Access server on browser:

        localhost:8080


*Note*:
- This is designed to be run within the provided docker environment provided by the Professor of CMPT373
