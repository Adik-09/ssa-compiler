#include "../../include/frontend/Dominator.h"
#include <algorithm>

void DominatorTree::compute(CFG &cfg)
{
    int n = cfg.blocks.size();
    cfg.dominators.resize(n);

    // Step 1: Initialize
    for (int i = 0; i < n; ++i)
    {
        if (i == 0)
        {
            cfg.dominators[i] = {0};
        }
        else
        {
            for (int j = 0; j < n; ++j)
                cfg.dominators[i].insert(j);
        }
    }

    bool changed = true;

    // Step 2: Iterative fixpoint refinement
    while (changed)
    {
        changed = false;

        for (int i = 1; i < n; ++i)
        {
            std::set<int> newDom;

            // Intersect dominator sets of all predecessors
            bool firstPred = true;

            for (int p : cfg.blocks[i].predecessors)
            {
                if (firstPred)
                {
                    newDom = cfg.dominators[p];
                    firstPred = false;
                }
                else
                {
                    std::set<int> temp;
                    std::set_intersection(
                        newDom.begin(), newDom.end(),
                        cfg.dominators[p].begin(),
                        cfg.dominators[p].end(),
                        std::inserter(temp, temp.begin()));
                    newDom = temp;
                }
            }

            newDom.insert(i); // A block always dominates itself

            if (newDom != cfg.dominators[i])
            {
                cfg.dominators[i] = newDom;
                changed = true;
            }
        }
    }
}

void DominatorTree::computeImmediateDominators(CFG &cfg)
{
    int n = cfg.blocks.size();

    cfg.idom.resize(n, -1);
    cfg.domTree.resize(n);

    cfg.idom[0] = -1; // entry has no idom

    for (int b = 1; b < n; ++b)
    {
        // The immediate dominator of b is the strict dominator of b
        // that is dominated by all other strict dominators of b.
        // Equivalently, it is the strict dominator with the LARGEST
        // dominator set (closest to b in the dom tree).
        int bestIdom = -1;
        int bestDomSize = -1;

        for (int d : cfg.dominators[b])
        {
            if (d == b)
                continue; // skip self

            // d is a strict dominator of b.
            // Check that d is dominated by all other strict dominators of b.
            // The idom is the one with the largest dominator set size
            // (deepest in the dominator tree).
            int domSize = (int)cfg.dominators[d].size();
            if (domSize > bestDomSize)
            {
                bestDomSize = domSize;
                bestIdom = d;
            }
        }

        cfg.idom[b] = bestIdom;
    }

    // Build dominator tree from idom
    for (int i = 1; i < n; ++i)
    {
        int parent = cfg.idom[i];
        if (parent >= 0)
            cfg.domTree[parent].push_back(i);
    }
}

void DominatorTree::computeDominanceFrontier(CFG &cfg)
{
    int n = cfg.blocks.size();
    cfg.dominanceFrontier.resize(n);

    // Standard algorithm from Cytron et al. (1991):
    // For each join point b (block with >= 2 predecessors),
    // walk each predecessor p up the dominator tree until idom(b),
    // adding b to DF(runner) at each step.
    for (int b = 0; b < n; ++b)
    {
        if (cfg.blocks[b].predecessors.size() >= 2)
        {
            for (int p : cfg.blocks[b].predecessors)
            {
                int runner = p;

                while (runner != -1 && runner != cfg.idom[b])
                {
                    cfg.dominanceFrontier[runner].insert(b);
                    runner = cfg.idom[runner];
                }
            }
        }
    }
}
