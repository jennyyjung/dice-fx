#pragma once

// Counts heap allocations and frees made by the current thread while an instance is alive.
class AllocationDetector
{
public:
    AllocationDetector();
    ~AllocationDetector();
    int count() const;

    AllocationDetector (const AllocationDetector&) = delete;
    AllocationDetector& operator= (const AllocationDetector&) = delete;
};
