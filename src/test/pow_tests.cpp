// Copyright (c) 2015-2022 The Bitcoin Core developers
// Distributed under the MIT software license, see the accompanying
// file COPYING or http://www.opensource.org/licenses/mit-license.php.

#include <chain.h>
#include <chainparams.h>
#include <pow.h>
#include <test/util/random.h>
#include <test/util/setup_common.h>

#include <boost/test/unit_test.hpp>

BOOST_FIXTURE_TEST_SUITE(pow_tests, BasicTestingSetup)

/* Test calculation of next difficulty target with DGW */
BOOST_AUTO_TEST_CASE(get_next_work)
{
    const auto chainParams = CreateChainParams(*m_node.args, CBaseChainParams::MAIN);
    // BTGS: mainnet uses ASERT; this test is about DGW, so it runs on a copy of the params with ASERT switched off
    Consensus::Params dgwParams = chainParams->GetConsensus();
    dgwParams.nPowASERTHeight = 0;

    static const std::vector<std::pair<uint32_t, uint32_t>> mainnet_data = {
        { 1408728124, 0x1b104be1U }, { 1408728332, 0x1b10e09eU }, { 1408728479, 0x1b11a33cU },
        { 1408728495, 0x1b121cf3U }, { 1408728608, 0x1b11951eU }, { 1408728744, 0x1b11abacU },
        { 1408728756, 0x1b118d9cU }, { 1408728950, 0x1b1123f9U }, { 1408729116, 0x1b1141bfU },
        { 1408729179, 0x1b110764U }, { 1408729305, 0x1b107556U }, { 1408729474, 0x1b104297U },
        { 1408729576, 0x1b1063d0U }, { 1408729587, 0x1b10e878U }, { 1408729647, 0x1b0dfaffU },
        { 1408729678, 0x1b0c9ab8U }, { 1408730179, 0x1b0c03d6U }, { 1408730862, 0x1b0dd168U },
        { 1408730914, 0x1b10b864U }, { 1408731242, 0x1b0fed89U }, { 1408731256, 0x1b113ff1U },
        { 1408732229, 0x1b10460bU }, { 1408732257, 0x1b13b83fU }, { 1408732489, 0x1b1418d4U }
    };

    // Construct a chain of block index entries
    std::list<CBlockIndex> blockidx;
    CBlockIndex* blockIndexLast{nullptr};

    for (const auto& [nTime, nBits] : mainnet_data) {
        auto& entry = blockidx.emplace_back();
        entry.nTime = nTime;
        entry.nBits = nBits;
        entry.pprev = blockIndexLast;
        blockIndexLast = &entry;
    }
    blockIndexLast->nHeight = 123456;
    assert(mainnet_data.size() == blockidx.size());

    CBlockHeader blockHeader;
    blockHeader.nTime = 1408732505; // Block #123457
    // BTGS: 200 s blocks -> DGW target 24*200 s (Dash 150 s gave 0x1b1441de)
    BOOST_CHECK_EQUAL(GetNextWorkRequired(blockIndexLast, &blockHeader, dgwParams), 0x1b0f3167U);

    // test special rules for slow blocks on devnet/testnet
    const auto chainParamsDev = CreateChainParams(*m_node.args, CBaseChainParams::DEVNET);

    // make sure normal rules apply
    blockHeader.nTime = 1408732505; // Block #123457
    BOOST_CHECK_EQUAL(GetNextWorkRequired(blockIndexLast, &blockHeader, chainParamsDev->GetConsensus()), 0x1b0f3167U); // BTGS

    // BTGS: the slow-block rule starts after 4 x 200 s = 800 s (Dash: 600 s)
    blockHeader.nTime = 1408733090; // 10m+1sec: still normal DGW
    BOOST_CHECK_EQUAL(GetNextWorkRequired(blockIndexLast, &blockHeader, chainParamsDev->GetConsensus()), 0x1b0f3167U);
    blockHeader.nTime = 1408733289; // exactly 800 s: still normal DGW
    BOOST_CHECK_EQUAL(GetNextWorkRequired(blockIndexLast, &blockHeader, chainParamsDev->GetConsensus()), 0x1b0f3167U);
    // 10x higher target
    blockHeader.nTime = 1408733290; // 801 s
    BOOST_CHECK_EQUAL(GetNextWorkRequired(blockIndexLast, &blockHeader, chainParamsDev->GetConsensus()), 0x1c00c8f8U);
    blockHeader.nTime = 1408733689; // Block #123457 (20m)
    BOOST_CHECK_EQUAL(GetNextWorkRequired(blockIndexLast, &blockHeader, chainParamsDev->GetConsensus()), 0x1c00c8f8U); // Block #123457 has 0x1c00c8f8
    // lowest diff possible
    blockHeader.nTime = 1408739690; // Block #123457 (2h+1sec)
    BOOST_CHECK_EQUAL(GetNextWorkRequired(blockIndexLast, &blockHeader, chainParamsDev->GetConsensus()), 0x207fffffU); // Block #123457 has 0x207fffff
    blockHeader.nTime = 1408743289; // Block #123457 (3h)
    BOOST_CHECK_EQUAL(GetNextWorkRequired(blockIndexLast, &blockHeader, chainParamsDev->GetConsensus()), 0x207fffffU); // Block #123457 has 0x207fffff

    // BTGS: DGW runs from block 1; with fewer than 25 blocks it returns the pow limit (new chain start)
    blockIndexLast->nHeight = 23;
    blockHeader.nTime = 1408732505;
    BOOST_CHECK_EQUAL(GetNextWorkRequired(blockIndexLast, &blockHeader, dgwParams), 0x1e0fffffU);
    blockIndexLast->nHeight = 24;
    BOOST_CHECK_EQUAL(GetNextWorkRequired(blockIndexLast, &blockHeader, dgwParams), 0x1b0f3167U);
}

/* Test the constraint on the upper bound for next work */
// BOOST_AUTO_TEST_CASE(get_next_work_pow_limit)
// {
//     const auto chainParams = CreateChainParams(*m_node.args, CBaseChainParams::MAIN);

//     int64_t nLastRetargetTime = 1231006505; // Block #0
//     CBlockIndex pindexLast;
//     pindexLast.nHeight = 2015;
//     pindexLast.nTime = 1233061996;  // Block #2015
//     pindexLast.nBits = 0x1d00ffff;
//     BOOST_CHECK_EQUAL(CalculateNextWorkRequired(&pindexLast, nLastRetargetTime, chainParams->GetConsensus()), 0x1d00ffffU);
// }

/* Test the constraint on the lower bound for actual time taken */
// BOOST_AUTO_TEST_CASE(get_next_work_lower_limit_actual)
// {
//     const auto chainParams = CreateChainParams(*m_node.args, CBaseChainParams::MAIN);

//     int64_t nLastRetargetTime = 1279008237; // Block #66528
//     CBlockIndex pindexLast;
//     pindexLast.nHeight = 68543;
//     pindexLast.nTime = 1279297671;  // Block #68543
//     pindexLast.nBits = 0x1c05a3f4;
//     BOOST_CHECK_EQUAL(CalculateNextWorkRequired(&pindexLast, nLastRetargetTime, chainParams->GetConsensus()), 0x1c0168fdU);
// }

/* Test the constraint on the upper bound for actual time taken */
// BOOST_AUTO_TEST_CASE(get_next_work_upper_limit_actual)
// {
//     const auto chainParams = CreateChainParams(*m_node.args, CBaseChainParams::MAIN);

//     int64_t nLastRetargetTime = 1263163443; // NOTE: Not an actual block time
//     CBlockIndex pindexLast;
//     pindexLast.nHeight = 46367;
//     pindexLast.nTime = 1269211443;  // Block #46367
//     pindexLast.nBits = 0x1c387f6f;
//     BOOST_CHECK_EQUAL(CalculateNextWorkRequired(&pindexLast, nLastRetargetTime, chainParams->GetConsensus()), 0x1d00e1fdU);
// }

/* BTGS: ASERT gives exact targets for known time offsets from the anchor (values come from the integer algorithm in pow.cpp) */
BOOST_AUTO_TEST_CASE(asert_next_work)
{
    const auto chainParams = CreateChainParams(*m_node.args, CBaseChainParams::MAIN);
    BOOST_CHECK_EQUAL(chainParams->GetConsensus().nPowASERTHeight, 2);
    BOOST_CHECK_EQUAL(chainParams->GetConsensus().nPowASERTHalfLife, 2400);

    Consensus::Params params = chainParams->GetConsensus();
    params.nPowASERTHeight = 10; // anchor = block 9
    params.nPowASERTHalfLife = 2400;
    params.nPowEmergencyDelay = 0; // this test is about plain ASERT; its header time is a fixed value, not a real child of last

    const int64_t anchorTime = 1700000000;
    std::list<CBlockIndex> blockidx;
    CBlockIndex* last{nullptr};
    for (int h = 0; h <= 19; ++h) {
        auto& entry = blockidx.emplace_back();
        entry.nHeight = h;
        entry.nTime = static_cast<uint32_t>(anchorTime);
        entry.nBits = 0x1b0f3167U;
        entry.pprev = last;
        last = &entry;
    }

    // block 19 is 10 blocks after the anchor, so the ideal schedule is 10 * 200 s = 2000 s
    CBlockHeader header;
    header.nTime = static_cast<uint32_t>(anchorTime);
    const auto next = [&](int64_t secondsSinceAnchor) {
        last->nTime = static_cast<uint32_t>(anchorTime + secondsSinceAnchor);
        return GetNextWorkRequired(last, &header, params);
    };
    BOOST_CHECK_EQUAL(next(2000), 0x1b0f3167U);                // on schedule: same target as the anchor
    BOOST_CHECK_EQUAL(next(2000 + 2400), 0x1b1e62ceU);         // one half-life late: target x2
    BOOST_CHECK_EQUAL(next(2000 - 2400), 0x1b0798b3U);         // one half-life early: target / 2
    BOOST_CHECK_EQUAL(next(2000 + 600), 0x1b12116eU);          // a quarter half-life late: target x 2^0.25
    BOOST_CHECK_EQUAL(next(2000 + 2400 * 300), 0x1e0fffffU);   // far too late: pow limit
    BOOST_CHECK_EQUAL(next(2000 - 2400 * 300), 0x01010000U);   // far too early: smallest target (1)
}

/* BTGS: anti-stall rule. A block more than nPowEmergencyDelay after its parent gets a target that is 2x easier per full nPowEmergencyStep beyond the delay */
BOOST_AUTO_TEST_CASE(asert_emergency_ease)
{
    // the shipped parameters: 2.5 h delay, 40 min step, on mainnet and testnet
    for (const auto& chain : {CBaseChainParams::MAIN, CBaseChainParams::TESTNET}) {
        const auto chainParams = CreateChainParams(*m_node.args, chain);
        BOOST_CHECK_EQUAL(chainParams->GetConsensus().nPowEmergencyDelay, 9000);
        BOOST_CHECK_EQUAL(chainParams->GetConsensus().nPowEmergencyStep, 2400);
        // must stay above the 2 h future-timestamp limit
        BOOST_CHECK(chainParams->GetConsensus().nPowEmergencyDelay > MAX_FUTURE_BLOCK_TIME);
    }

    const auto chainParams = CreateChainParams(*m_node.args, CBaseChainParams::MAIN);
    Consensus::Params params = chainParams->GetConsensus();
    params.nPowASERTHeight = 10; // anchor = block 9
    params.nPowASERTHalfLife = 2400;
    params.nPowEmergencyDelay = 9000;
    params.nPowEmergencyStep = 2400;

    const int64_t anchorTime = 1700000000;
    const unsigned int anchorBits = 0x1b0f3167U;
    std::list<CBlockIndex> blockidx;
    CBlockIndex* last{nullptr};
    for (int h = 0; h <= 19; ++h) {
        auto& entry = blockidx.emplace_back();
        entry.nHeight = h;
        entry.nTime = static_cast<uint32_t>(anchorTime);
        entry.nBits = anchorBits;
        entry.pprev = last;
        last = &entry;
    }
    // block 19 is on schedule (10 blocks * 200 s after the anchor), so ASERT alone gives the anchor target
    last->nTime = static_cast<uint32_t>(anchorTime + 2000);

    const arith_uint256 powLimit = UintToArith256(params.powLimit);
    arith_uint256 base;
    base.SetCompact(anchorBits);

    // candidate block `gap` seconds after its parent
    const auto next = [&](int64_t gap) {
        CBlockHeader header;
        header.nTime = static_cast<uint32_t>(last->nTime + gap);
        return GetNextWorkRequired(last, &header, params);
    };
    // expected: base target shifted left by `steps`, capped at the pow limit
    const auto eased = [&](int steps) {
        arith_uint256 t = base << steps;
        if (t > powLimit) t = powLimit;
        return t.GetCompact();
    };

    // normal blocks and anything up to and including the delay: untouched
    BOOST_CHECK_EQUAL(next(200), anchorBits);
    BOOST_CHECK_EQUAL(next(7200), anchorBits);   // a miner timestamping 2 h ahead gains nothing
    BOOST_CHECK_EQUAL(next(9000), anchorBits);   // exactly the delay
    BOOST_CHECK_EQUAL(next(9000 + 2399), anchorBits); // not yet one full step
    BOOST_CHECK_EQUAL(next(-100), anchorBits);   // timestamp before the parent

    // one full step beyond the delay: target x2 (same compact value as the ASERT x2 case above)
    BOOST_CHECK_EQUAL(next(9000 + 2400), 0x1b1e62ceU);
    BOOST_CHECK_EQUAL(next(9000 + 2400), eased(1));
    BOOST_CHECK_EQUAL(next(9000 + 2400 * 2), eased(2));
    BOOST_CHECK_EQUAL(next(9000 + 2400 * 2 + 2399), eased(2));
    BOOST_CHECK_EQUAL(next(9000 + 2400 * 3), eased(3));
    BOOST_CHECK_EQUAL(next(9000 + 2400 * 10), eased(10));

    // far beyond: capped at the pow limit, no overflow even for huge gaps
    BOOST_CHECK_EQUAL(next(9000 + 2400 * 40), powLimit.GetCompact());
    BOOST_CHECK_EQUAL(next(9000 + 2400 * 300), powLimit.GetCompact());
    BOOST_CHECK_EQUAL(next(int64_t{3} * 365 * 24 * 3600), powLimit.GetCompact());

    // rule off: a huge gap changes nothing
    params.nPowEmergencyDelay = 0;
    BOOST_CHECK_EQUAL(next(9000 + 2400 * 10), anchorBits);
    params.nPowEmergencyDelay = 9000;
    params.nPowEmergencyStep = 0;
    BOOST_CHECK_EQUAL(next(9000 + 2400 * 10), anchorBits);
}

BOOST_AUTO_TEST_CASE(CheckProofOfWork_test_negative_target)
{
    const auto consensus = CreateChainParams(*m_node.args, CBaseChainParams::MAIN)->GetConsensus();
    uint256 hash;
    unsigned int nBits;
    nBits = UintToArith256(consensus.powLimit).GetCompact(true);
    hash.SetHex("0x1");
    BOOST_CHECK(!CheckProofOfWork(hash, nBits, consensus));
}

BOOST_AUTO_TEST_CASE(CheckProofOfWork_test_overflow_target)
{
    const auto consensus = CreateChainParams(*m_node.args, CBaseChainParams::MAIN)->GetConsensus();
    uint256 hash;
    unsigned int nBits{~0x00800000U};
    hash.SetHex("0x1");
    BOOST_CHECK(!CheckProofOfWork(hash, nBits, consensus));
}

BOOST_AUTO_TEST_CASE(CheckProofOfWork_test_too_easy_target)
{
    const auto consensus = CreateChainParams(*m_node.args, CBaseChainParams::MAIN)->GetConsensus();
    uint256 hash;
    unsigned int nBits;
    arith_uint256 nBits_arith = UintToArith256(consensus.powLimit);
    nBits_arith *= 2;
    nBits = nBits_arith.GetCompact();
    hash.SetHex("0x1");
    BOOST_CHECK(!CheckProofOfWork(hash, nBits, consensus));
}

BOOST_AUTO_TEST_CASE(CheckProofOfWork_test_biger_hash_than_target)
{
    const auto consensus = CreateChainParams(*m_node.args, CBaseChainParams::MAIN)->GetConsensus();
    uint256 hash;
    unsigned int nBits;
    arith_uint256 hash_arith = UintToArith256(consensus.powLimit);
    nBits = hash_arith.GetCompact();
    hash_arith *= 2; // hash > nBits
    hash = ArithToUint256(hash_arith);
    BOOST_CHECK(!CheckProofOfWork(hash, nBits, consensus));
}

BOOST_AUTO_TEST_CASE(CheckProofOfWork_test_zero_target)
{
    const auto consensus = CreateChainParams(*m_node.args, CBaseChainParams::MAIN)->GetConsensus();
    uint256 hash;
    unsigned int nBits;
    arith_uint256 hash_arith{0};
    nBits = hash_arith.GetCompact();
    hash = ArithToUint256(hash_arith);
    BOOST_CHECK(!CheckProofOfWork(hash, nBits, consensus));
}

BOOST_AUTO_TEST_CASE(GetBlockProofEquivalentTime_test)
{
    const auto chainParams = CreateChainParams(*m_node.args, CBaseChainParams::MAIN);
    std::vector<CBlockIndex> blocks(10000);
    for (int i = 0; i < 10000; i++) {
        blocks[i].pprev = i ? &blocks[i - 1] : nullptr;
        blocks[i].nHeight = i;
        blocks[i].nTime = 1269211443 + i * chainParams->GetConsensus().nPowTargetSpacing;
        blocks[i].nBits = 0x207fffff; /* target 0x7fffff000... */
        blocks[i].nChainWork = i ? blocks[i - 1].nChainWork + GetBlockProof(blocks[i - 1]) : arith_uint256(0);
    }

    for (int j = 0; j < 1000; j++) {
        CBlockIndex *p1 = &blocks[InsecureRandRange(10000)];
        CBlockIndex *p2 = &blocks[InsecureRandRange(10000)];
        CBlockIndex *p3 = &blocks[InsecureRandRange(10000)];

        int64_t tdiff = GetBlockProofEquivalentTime(*p1, *p2, *p3, chainParams->GetConsensus());
        BOOST_CHECK_EQUAL(tdiff, p1->GetBlockTime() - p2->GetBlockTime());
    }
}

void sanity_check_chainparams(const ArgsManager& args, std::string chainName)
{
    const auto chainParams = CreateChainParams(args, chainName);
    const auto consensus = chainParams->GetConsensus();

    // hash genesis is correct
    BOOST_CHECK_EQUAL(consensus.hashGenesisBlock, chainParams->GenesisBlock().GetHash());

    // target timespan is an even multiple of spacing
    BOOST_CHECK_EQUAL(consensus.nPowTargetTimespan % consensus.nPowTargetSpacing, 0);

    // genesis nBits is positive, doesn't overflow and is lower than powLimit
    arith_uint256 pow_compact;
    bool neg, over;
    pow_compact.SetCompact(chainParams->GenesisBlock().nBits, &neg, &over);
    BOOST_CHECK(!neg && pow_compact != 0);
    BOOST_CHECK(!over);
    BOOST_CHECK(UintToArith256(consensus.powLimit) >= pow_compact);

    // check max target * 4*nPowTargetTimespan doesn't overflow -- see pow.cpp:CalculateNextWorkRequired()
    if (!consensus.fPowNoRetargeting) {
        arith_uint256 targ_max{UintToArith256(uint256S("0xFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFF"))};
        targ_max /= consensus.nPowTargetTimespan*4;
        // for devnets pow-no-retargeting may work as non-expected but it's a breaking change to fix it
        // TODO: remove this special case for devnet
        if (chainName != CBaseChainParams::DEVNET) {
            BOOST_CHECK(UintToArith256(consensus.powLimit) < targ_max);
        }
    }
}

BOOST_AUTO_TEST_CASE(ChainParams_MAIN_sanity)
{
    sanity_check_chainparams(*m_node.args, CBaseChainParams::MAIN);
}

BOOST_AUTO_TEST_CASE(ChainParams_REGTEST_sanity)
{
    sanity_check_chainparams(*m_node.args, CBaseChainParams::REGTEST);
}

BOOST_AUTO_TEST_CASE(ChainParams_TESTNET_sanity)
{
    sanity_check_chainparams(*m_node.args, CBaseChainParams::TESTNET);
}

BOOST_AUTO_TEST_CASE(ChainParams_DEVNET_sanity)
{
    gArgs.SoftSetBoolArg("-devnet", true);
    sanity_check_chainparams(*m_node.args, CBaseChainParams::DEVNET);
    gArgs.ForceRemoveArg("devnet");
}

BOOST_AUTO_TEST_SUITE_END()
