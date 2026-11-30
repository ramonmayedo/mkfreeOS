target_sources(kernel PRIVATE
    BlockCache.cc
    BlockBufferAllocator.cc
    policies/LegacyAgePolicy.cc
    policies/AdaptiveWeightedAgingPolicy.cc
)
