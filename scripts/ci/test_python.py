#!/usr/bin/env python3
"""Run real unittest discovery and emit a small counted JUnit report."""
import io
from pathlib import Path
import sys
import unittest
import xml.etree.ElementTree as ET

class Recorded(unittest.TextTestResult):
    def __init__(self,*args,**kwargs):
        super().__init__(*args,**kwargs); self.records=[]
    def addSuccess(self,test):
        super().addSuccess(test); self.records.append((test,'success',''))
    def addFailure(self,test,error):
        super().addFailure(test,error); self.records.append((test,'failure',self._exc_info_to_string(error,test)))
    def addError(self,test,error):
        super().addError(test,error); self.records.append((test,'error',self._exc_info_to_string(error,test)))
    def addSkip(self,test,reason):
        super().addSkip(test,reason); self.records.append((test,'skipped',reason))

def main():
    suite=unittest.defaultTestLoader.discover('tests/foundation',pattern='test_*.py')
    result=unittest.TextTestRunner(verbosity=2,resultclass=Recorded).run(suite)
    root=ET.Element('testsuite',name='foundation-python',tests=str(result.testsRun),failures=str(len(result.failures)),errors=str(len(result.errors)),skipped=str(len(result.skipped)))
    for test,outcome,text in result.records:
        case=ET.SubElement(root,'testcase',name=test.id(),classname=test.__class__.__name__)
        if outcome!='success': ET.SubElement(case,outcome).text=text
    target=Path('artifacts/python.xml'); target.parent.mkdir(exist_ok=True); ET.ElementTree(root).write(target,encoding='unicode')
    return 0 if result.wasSuccessful() and result.testsRun>0 and not result.skipped else 1

if __name__=='__main__': raise SystemExit(main())
