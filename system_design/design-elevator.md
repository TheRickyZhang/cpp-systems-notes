Basic idea: we want to alternate sweeps up and down
Naive approaches are going towards closest request, but that can starve, or going in time order, which can produce unbounded wait

When getting requests, add to either the up or down heap. We only process the floors that are in the heap matching with our direction; if no more elements, then we switch direction

Extensions: how to delegate to multiple elevators? Probably best is some wait time + stopped floors * estimated wait

What if traffic load is unbalanced in predictable way at a time?

How to handle issue with current algorithm that elevators may tend to clump up? Potentially involve heuristics
