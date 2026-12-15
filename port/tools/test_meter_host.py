"""Verify native bindings preserve original health and life transitions."""
from pathlib import Path
import unittest
import hostgen, meter_host
from test_tornado_host import function

ROOT=Path(__file__).resolve().parents[2]

class MeterAdapterTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        original=(ROOT/'src/actors/dMeter_c.cpp').read_text(encoding='utf-8')
        cls.before,_=hostgen.transform(original.removeprefix('//cpp\n'))
        cls.after=meter_host.transform(ROOT,cls.before)

    def test_original_health_state_machine_is_preserved(self):
        sig='void dMeter_c::UpdateHealthMeter()'
        after=function(self.after,sig)
        for event in ('life-loss-before','life-loss-after'):
            after=after.replace(f'    pc_meter_observe("{event}",this);\n','')
        self.assertEqual(function(self.before,sig),after)

    def test_original_behavior_except_typed_fader_and_observer(self):
        sig='int dMeter_c::Behavior()'
        after=function(self.after,sig).replace('\n    PcMeterFrame pc_meter_frame(this);','')
        after=after.replace('reinterpret_cast<dFader_c *>(data_0209f5bc)->IsAtStart()', 'data_0209f5bc->v5()')
        self.assertEqual(function(self.before,sig),after)

    def test_original_resource_initialization_is_preserved(self):
        sig='int dMeter_c::InitResources()'
        after=function(self.after,sig).replace('    pc_meter_observe("init",this);\n','')
        self.assertEqual(function(self.before,sig),after)

if __name__=='__main__':unittest.main()
