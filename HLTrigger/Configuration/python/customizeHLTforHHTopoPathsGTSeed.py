"""HH TOPO HLT paths seeded directly by the P2GT TOPO algorithm bits (user decision 2026-12-07): no HLT-side float
emulation of the L1 TOPO and no L1-menu AND. ML@L1 hackathon 2026, topo-hackathon-2026 projects/hlt-topo-paths
(README "GT-seeded paths"; thresholds: thresholds_gtseed.py / .csv).

    from HLTrigger.Configuration.customizeHLTforHHTopoPathsGTSeed import customizeHLTforHHTopoPathsGTSeed
    process = customizeHLTforHHTopoPathsGTSeed(process, config="all")   # after the HLT menu and the P2GT menu are loaded

config: "perchannel", "twomodel", "allhh" or "all".
  perchannel  TopoHH4b -> the 4b paths; TopoHHbbttHad / Mu / Ele -> the tau_h tau_h / tau_h tau_mu / tau_h tau_e paths
  twomodel    TopoHH4bTrim -> 4b; TopoHHbbttMulti -> the three bbtautau paths (suffix _L1TwoModel)
  allhh       TopoHHAll -> every path (suffix _L1AllHH)
The GT TOPO conditions (L1GTTopoBDTCond, agent L: L1Trigger/Phase2L1GT/python/l1tGTTopoMenu_cff.py) are added to the P2GT
menu and its algo block if not there yet; the PF-unique 4b variants use extra conditions on the same models at the tight
thresholds (<name>Tight, 2^-12 grid): seed = p<TOPO> and (p<TOPO>Tight or a PF-building seed). Each path is seeded by a
PathStatusFilter on the GT algorithm path(s), as the Phase-2 menu seeds its paths. The HLT part (PF + AK4 PUPPI jets, the
b-tag jet requirement, ParT, hltPFPuppiHT, leptons, TopoJetsXGBProducer + HLTFloatThresholdFilter) is that of
customizeHLTforHHTopoPaths (shared modules), with the HLT thresholds re-derived for these seeds (THR_GT: +100 Hz, or the rate
freed by the 6 b-tag paths, of stitched minimum bias + QCD outside the HLT menu; tt not budgeted).
customizeHLTforHHTopoPaths (the emulator-based paths) is unchanged and can be applied in the same process.
"""
import FWCore.ParameterSet.Config as cms
from HLTrigger.Configuration.customizeHLTforHHTopoPaths import (_hlt_topo, _ele_chain, _thr, _get, _menu, JETRECO, PART, MUISO)

PF_EXPR = "pDoublePuppiJet112_112 or pPuppiHT450 or ( pPuppiHT400 and pQuadJet70_55_40_40 ) or pDoublePuppiTau52_52"
# tight conditions of the PF-unique variants: name -> (base TOPO, threshold on the 2^-12 grid)
# (2026-12-08: agent L's final no-MET models; v0.0 L1 menu AND score at 10 kHz, avg_cal, 2^-12 grid; thresholds_gtseed.py)
TIGHT = {"TopoHH4bTight": ("TopoHH4b", 5.614990234375), "TopoHH4bTrimTight": ("TopoHH4bTrim", 5.68310546875),
         "TopoHHAllTight": ("TopoHHAll", 5.403564453125)}
CONFIGS = {  # config -> (path suffix, {path: TOPO}, 4b tight TOPO, with the b-tag replacement paths)
    "perchannel": ("", {"hh4b": "TopoHH4b", "had": "TopoHHbbttHad", "mu": "TopoHHbbttMu", "ele": "TopoHHbbttEle"},
                   "TopoHH4bTight", True),
    "twomodel": ("_L1TwoModel", {"hh4b": "TopoHH4bTrim", "had": "TopoHHbbttMulti", "mu": "TopoHHbbttMulti",
                                 "ele": "TopoHHbbttMulti"}, "TopoHH4bTrimTight", False),
    "allhh": ("_L1AllHH", {p: "TopoHHAll" for p in ("hh4b", "had", "mu", "ele")}, "TopoHHAllTight", False),
}
# HLT thresholds (mean margin of the fold models; thresholds_gtseed.csv, deployed rows)
THR_GT = {   # 2026-12-14: no-MET L1 TOPOs at the lowered working points (7.5 kHz union pure rate outside v0.0, l1_wp_lowered.py)
    "perchannel": {"hh4b": 5.0228, "hh4b_pfu": 4.2528, "hh4b_replace": 3.9401, "hh4b_replace_pfu": 3.5064,
                   "had": 0.9965, "mu": 2.0287, "ele": 2.8526},
    "twomodel": {"hh4b": 4.9415, "hh4b_pfu": 4.2144, "had": 1.9535, "mu": 2.3167, "ele": 3.1528},
    "allhh": {"hh4b": 5.1766, "hh4b_pfu": 4.3920, "had": 2.0766, "mu": 2.3949, "ele": 3.3198},
}
TITLE = {"had": "TauhTauh", "mu": "TauhTaumu", "ele": "TauhTaue"}


def _add_gt_conditions(process, names):
    """Add the GT TOPO conditions (and tight variants) that are not in the process yet."""
    from L1Trigger.Phase2L1GT.l1tGTTopoMenu_cff import TOPOS, customiseGTTopoMenu
    todo = {}
    for n in names:
        if hasattr(process, n):
            continue
        if n in TOPOS:
            todo[n] = TOPOS[n]
        else:
            base, thr = TIGHT[n]
            model, colls, _ = TOPOS[base]
            todo[n] = (model, colls, thr)
    if todo:   # customiseGTTopoInputs inside is idempotent; the nano table L1TopoScore gets these conditions' margins
        process = customiseGTTopoMenu(process, todo)
    return process


def define(process, config="all"):
    """GT conditions, modules and paths (not scheduled). Returns the path names."""
    cfgs = list(CONFIGS) if config == "all" else [config]
    names = []
    for c in cfgs:
        names += list(set(CONFIGS[c][1].values())) + [CONFIGS[c][2]]
    process = _add_gt_conditions(process, sorted(set(names)))
    # HLT modules shared with customizeHLTforHHTopoPaths (created here if that customisation is not applied)
    if not hasattr(process, "hltPFPuppiJetForBtagSelectorPt30Eta2p5Topo"):
        process.hltPFPuppiJetForBtagSelectorPt30Eta2p5Topo = _menu("hltPFJetForBtagSelector").clone(MaxEta=2.5)
    ele_items, ele_last = _ele_chain(process)
    if not hasattr(process, "hltHH4bTopoScore"):
        process.hltHH4bTopoScore = _hlt_topo("hh4b")
    for ch in ("had", "mu"):
        if not hasattr(process, f"hltHHbbtt{ch}TopoScore"):
            setattr(process, f"hltHHbbtt{ch}TopoScore", _hlt_topo(ch))
    if not hasattr(process, "hltHHbbtteleTopoScore"):
        process.hltHHbbtteleTopoScore = _hlt_topo("ele", ele_filter=ele_last)

    def path(name, items):
        seq = _get(process, "HLTBeginSequence")
        for it in items:
            seq = seq + (it if not isinstance(it, str) else _get(process, it))
        setattr(process, name, cms.Path(seq + _get(process, "HLTEndSequence")))
        return name

    def seed(label, expr):
        setattr(process, label, cms.EDFilter("PathStatusFilter", logicalExpression=cms.string(expr)))
        return label

    common = JETRECO + PART + ["hltPFPuppiHT"]
    out = []
    for c in cfgs:
        sfx, route, tight, replace = CONFIGS[c]
        th = THR_GT[c]
        tag = sfx.lstrip("_") or "PerChannel"
        t4 = route["hh4b"]
        s4 = seed(f"hltL1sGT{t4}{tag}", f"p{t4}")
        s4pfu = seed(f"hltL1sGT{t4}PFUnique{tag}", f"p{t4} and ( p{tight} or {PF_EXPR} )")
        wps = [("Add100Hz", s4, "hh4b"), ("Add100HzPFUnique", s4pfu, "hh4b_pfu")]
        if replace:
            wps += [("ReplaceBTag", s4, "hh4b_replace"), ("ReplaceBTagPFUnique", s4pfu, "hh4b_replace_pfu")]
        for lab, sd, k in wps:
            setattr(process, f"hltHH4bTopo{lab}GT{tag}", _thr("hltHH4bTopoScore:score", th[k]))
            out.append(path(f"HLT_PFPuppiTOPO_HH4b_GTTOPO_{lab}{sfx}", [sd] + common + ["hltHH4bTopoScore", f"hltHH4bTopo{lab}GT{tag}"]))
        for ch, extra in (("had", []), ("mu", MUISO), ("ele", ele_items)):
            tb = route[ch]
            sd = seed(f"hltL1sGT{tb}{TITLE[ch]}{tag}", f"p{tb}")
            setattr(process, f"hltHHbbtt{ch}TopoAdd100HzGT{tag}", _thr(f"hltHHbbtt{ch}TopoScore:score", th[ch]))
            out.append(path(f"HLT_PFPuppiTOPO_HHbbtautau_{TITLE[ch]}_GTTOPO_Add100Hz{sfx}",
                            [sd] + common + extra + [f"hltHHbbtt{ch}TopoScore", f"hltHHbbtt{ch}TopoAdd100HzGT{tag}"]))
    return out


def customizeHLTforHHTopoPathsGTSeed(process, config="all"):
    names = define(process, config)
    if process.schedule is None:
        raise RuntimeError("customizeHLTforHHTopoPathsGTSeed: the process has no schedule")
    sched = [x.label_() for x in process.schedule]
    pos = sched.index("HLTriggerFinalPath") if "HLTriggerFinalPath" in sched else \
        max(i for i, n in enumerate(sched) if n.startswith("HLT_")) + 1
    for k, p in enumerate(names):
        process.schedule.insert(pos + k, getattr(process, p))
    return process
