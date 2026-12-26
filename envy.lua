-- nanoprintf's toolchain manifest, and envy's root marker. The cache lives under
-- build/ with everything else this repo generates, so no build step writes to $HOME.
-- `make clean` spares it; `rm -rf build` does not. `envy cache --shared` or
-- ENVY_CACHE_ROOT opts into a shared cache.

-- @envy schema "1"
-- @envy version "0.10.0"
-- @envy sha256sums "65390fae69978ff9ede62a041d03f558dc8bcaece41016768af6ecb59bc69d4a"
-- @envy bin "bin"
-- @envy cache-local "build/envy-cache"
-- @envy platforms "all"
-- @envy root "true"

BUNDLES = {
  ["envy"] = {
    identity = "envy.package-specs@r9",
    source = "https://github.com/envy-package-manager/package-specs.git",
    ref = "21ed35ea163297b4cb6041698483b51d8f4d75e0",
  },
}

PACKAGES = {
  { spec = "envy.doctest-cpp@r0", bundle = "envy", options = { version = "2.5.3" } },

  { spec = "envy.ruff@r2", bundle = "envy", options = { version = "0.16.8" } },

  { spec = "envy.python@r3", bundle = "envy",
    options = { version = "3.14.7", release = "20260901",
                provide_python = true, provide_python3 = true } },
}
