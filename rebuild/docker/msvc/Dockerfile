# MSVC (VS2019 16.x build tools, v142) + Windows SDK under Wine, via mstorsjo/msvc-wine
# (third_party/msvc-wine @ 5dd115047b7ddcbb53cbc8b5b14163a20f4334fe). Licence accepted via --accept-license.
FROM ubuntu:24.04
RUN apt-get update && \
    DEBIAN_FRONTEND=noninteractive apt-get install -y wine64 python3 msitools ca-certificates winbind p7zip-full cabextract && \
    apt-get clean -y && rm -rf /var/lib/apt/lists/*
RUN $(command -v wine64 || command -v wine || false) wineboot --init && \
    while pgrep wineserver > /dev/null; do sleep 1; done
WORKDIR /opt/msvc
COPY lowercase fixinclude install.sh vsdownload.py msvctricks.cpp ./
COPY wrappers/* ./wrappers/
COPY patches ./patches
RUN PYTHONUNBUFFERED=1 ./vsdownload.py --accept-license --major 16 --architecture x86 --dest /opt/msvc && \
    ./install.sh /opt/msvc && \
    rm -rf lowercase fixinclude install.sh vsdownload.py wrappers patches
COPY msvcenv-native.sh /opt/msvc
