#ifndef SEVEN_SEGMENT_H
#define SEVEN_SEGMENT_H

void SevenSegment_Init(void);
void SevenSegment_ScanTick(void);
void SevenSegment_ShowFault(void);
void SevenSegment_ShowTemperature(float temperature_c);
void SevenSegment_ShowTestNumber(void);

#endif /* SEVEN_SEGMENT_H */
