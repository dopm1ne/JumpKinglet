import unittest
from validate_reference_recapture import EXPECTED, CONTINUOUS, evidence

class EvidenceTests(unittest.TestCase):
    def test_missing_stays_missing(self):
        r = evidence({"case_coverage": {}}, [], [])
        self.assertEqual(len(r["independent"]), 12)
        self.assertEqual(len(r["continuous"]), 21)
        self.assertNotIn("pass_sampled", r["independent"].values())

    def test_old_fixture_not_accepted(self):
        name = next(iter(EXPECTED))
        row = {"case":name,"arm":"candidate","classification":"within_tolerance",
               "compared_ticks":"48","expected_ticks":"48","invalid_seeds":"0"}
        r = evidence({"case_coverage":{name:"unchanged"}}, [row], [])
        self.assertEqual(r["independent"][name],"missing_or_unchanged")
        r = evidence({"case_coverage":{name:"fresh_candidate"}}, [row], [])
        self.assertEqual(r["independent"][name],"pass_sampled")
        row["invalid_seeds"]="1"
        r = evidence({"case_coverage":{name:"fresh_candidate"}}, [row], [])
        self.assertEqual(r["independent"][name],"incomplete_or_different")

    def test_continuous_short_or_partial(self):
        name = next(iter(CONTINUOUS))
        n = str(CONTINUOUS[name])
        row = {"case":name,"classification":"within_tolerance","independent_classification":"within_tolerance",
               "ticks":n,"compared":n,"independent_compared":n,"invalid_seed_rows":"0"}
        r = evidence({"case_coverage":{}}, [], [row])
        self.assertEqual(r["continuous"][name],"pass_sampled")
        row["compared"]="1"
        r = evidence({"case_coverage":{}}, [], [row])
        self.assertEqual(r["continuous"][name],"incomplete_or_different")

if __name__ == "__main__":
    unittest.main()
