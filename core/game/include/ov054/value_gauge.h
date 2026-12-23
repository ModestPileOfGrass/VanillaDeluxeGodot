#pragma once

class Process;

struct ProcessKind;
class ValueGauge;


Process *CreateValueGauge(void);

extern ProcessKind gValueGaugeRecord;
