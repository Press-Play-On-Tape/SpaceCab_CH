#pragma once

template<typename T> T absT(const T & v) {

    return (v < 0) ? -v : v;

}

template<typename T> T clampT(const T & v, const T & lo, const T & hi) {

    return v < lo ? lo : (v > hi ? hi : v);

}
