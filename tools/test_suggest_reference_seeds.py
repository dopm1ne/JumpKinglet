import unittest
from audit_long_seeds import ROWS, UNIT, contacts
from suggest_reference_seeds import propose, category

class SeedTests(unittest.TestCase):
    def setUp(self):
        self.rows = [[0]*ROWS for _ in range(7)]
        self.rows[0][30] = self.rows[6][30] = (1<<60)-1
        self.wind = [False]*43

    def test_snow_support(self):
        p = propose(self.rows, self.wind, 'matrix_surface_SnowBlock_7', 200*UNIT, 240*UNIT)
        self.assertIsNotNone(p)
        self.assertEqual(p['screen'], 43)
        self.assertEqual(p['support_material'], 'snow')
        self.assertFalse(contacts(self.rows,p['x_q8'],p['y_q8']))
        self.assertTrue(contacts(self.rows,p['x_q8'],p['y_q8']+UNIT))

    def test_fall_clear(self):
        p = propose(self.rows, self.wind, 'matrix_fall_SnowBlock_32', 200*UNIT, 240*UNIT)
        self.assertEqual(p['drop_pixels'],32)
        for y in range(p['y_q8'],p['y_q8']+32*UNIT,UNIT):
            self.assertFalse(contacts(self.rows,p['x_q8'],y))

    def test_missing_material(self):
        self.assertIsNone(propose(self.rows,self.wind,'ice_slide',200*UNIT,240*UNIT))
        self.assertIsNone(propose(self.rows,self.wind,'matrix_wind',200*UNIT,240*UNIT))

if __name__ == '__main__':
    unittest.main()
