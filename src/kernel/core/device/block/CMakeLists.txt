add_subdirectory(cache)

target_sources(kernel PRIVATE
    BlockManager.cc
    BlockCacheDevice.cc
)
