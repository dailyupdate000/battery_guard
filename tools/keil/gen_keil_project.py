#!/usr/bin/env python3
"""
gen_keil_project.py -- (re)generate keil/BatteryGuardian.uvprojx.

    python tools/keil/gen_keil_project.py

Two targets, one per MCU:
    BG_F103   STM32F103C8  (Blue Pill)   pack Keil.STM32F1xx_DFP
    BG_F429   STM32F429ZI  (also fine for any 1 MB / 2 MB F429: change the
              device in Options > Device; the code needs sectors 10 and 11)

Compiler: ARM Compiler 6 (armclang), MicroLIB, -O2 (Optim 3), C11.
No RTE components: the CMSIS headers, ST's startup and system files
(firmware/third_party/cmsis, Apache-2.0) and ST's HAL drivers
(firmware/third_party/stm32f1xx_hal_driver / stm32f4xx_hal_driver, BSD-3-Clause)
are vendored, so the project builds the same on a PC that has only the device
pack for the debugger / flash download. The HAL sources are in the ST_HAL group;
each port's stm32f*xx_hal_conf.h enables only the modules the firmware uses.
Stack size for Keil builds is set in the startup .s files (Stack_Size).

Device entries checked against the pack description files:
Keil.STM32F1xx_DFP 2.4.1 (STM32F103C8: Flash/STM32F10x_128.FLM, SVD/STM32F103xx.svd)
and Keil.STM32F4xx_DFP 2.17.1 (CMSIS/Flash, CMSIS/SVD).
NOT yet opened in uVision (docs/07_unconfirmed.md).
Standard library only.
"""
import os
import sys
from xml.sax.saxutils import escape

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..', '..'))
KEIL = os.path.join(ROOT, 'keil')

F103 = dict(
    name='BG_F103', device='STM32F103C8', define='STM32F103xB',
    pack='Keil.STM32F1xx_DFP.2.4.1',
    cpu='IRAM(0x20000000,0x00005000) IROM(0x08000000,0x00010000) CPUTYPE("Cortex-M3") CLOCK(8000000) ELITTLE',
    flash=0x10000, sram=0x5000, algo='STM32F10x_128', algo_dir='Flash', svd='SVD\\STM32F103xx.svd', dlg='-pCM3',
    sct='BatteryGuardian_F103.sct', hal='firmware/port/stm32f1/hal_stm32f1.c',
    startup='firmware/third_party/cmsis/Device/ST/STM32F1xx/Source/startup_stm32f103xb.s',
    dev_inc='firmware/third_party/cmsis/Device/ST/STM32F1xx/Include',
    port_dir='firmware/port/stm32f1', hal_drv='firmware/third_party/stm32f1xx_hal_driver',
    system='firmware/third_party/cmsis/Device/ST/STM32F1xx/Source/system_stm32f1xx.c')
F429 = dict(
    name='BG_F429', device='STM32F429ZITx', define='STM32F429xx',
    pack='Keil.STM32F4xx_DFP.2.17.1',
    cpu='IRAM(0x20000000,0x00030000) IRAM2(0x10000000,0x00010000) IROM(0x08000000,0x00200000) CPUTYPE("Cortex-M4") FPU2 CLOCK(16000000) ELITTLE',
    flash=0x200000, sram=0x30000, algo='STM32F4xx_2048', algo_dir='CMSIS\\Flash', svd='CMSIS\\SVD\\STM32F429.svd', dlg='-pCM4',
    sct='BatteryGuardian_F429.sct', hal='firmware/port/stm32f4/hal_stm32f4.c',
    startup='firmware/third_party/cmsis/Device/ST/STM32F4xx/Source/startup_stm32f429xx.s',
    dev_inc='firmware/third_party/cmsis/Device/ST/STM32F4xx/Include',
    port_dir='firmware/port/stm32f4', hal_drv='firmware/third_party/stm32f4xx_hal_driver',
    system='firmware/third_party/cmsis/Device/ST/STM32F4xx/Source/system_stm32f4xx.c')
TARGETS = [F103, F429]

COMMON = ['firmware/core', 'firmware/drivers', 'firmware/app']
INCLUDES = ['firmware/core', 'firmware/hal', 'firmware/app', 'firmware/drivers', 'firmware/port/common',
            'firmware/third_party/cmsis/Core/Include']


def rel(p):
    return os.path.relpath(os.path.join(ROOT, p), KEIL).replace('/', '\\')


def flash_dll(c):
    return ('UL2CM3(-S0 -C0 -P0 -FD20000000 -FC1000 -FN1 -FF0%s '
            '-FS08000000 -FL0%X -FP0($$Device:%s$%s\\%s.FLM))'
            % (c['algo'], c['flash'], c['device'], c['algo_dir'], c['algo']))


def file_xml(path, ftype):
    return ('            <File>\n              <FileName>%s</FileName>\n              <FileType>%d</FileType>\n'
            '              <FilePath>%s</FilePath>\n            </File>' % (os.path.basename(path), ftype, escape(rel(path))))


def groups_xml(c):
    out = []
    for folder in COMMON:
        d = os.path.join(ROOT, folder)
        files = sorted(f for f in os.listdir(d) if f.endswith('.c'))
        out.append('        <Group>\n          <GroupName>%s</GroupName>\n          <Files>' % folder.split('/')[-1])
        out += [file_xml(folder + '/' + f, 1) for f in files]
        out.append('          </Files>\n        </Group>')
    out.append('        <Group>\n          <GroupName>port</GroupName>\n          <Files>')
    out.append(file_xml(c['hal'], 1))
    out.append(file_xml(c['startup'], 2))
    out.append(file_xml(c['system'], 1))
    out.append('          </Files>\n        </Group>')
    src = os.path.join(ROOT, c['hal_drv'], 'Src')
    out.append('        <Group>\n          <GroupName>ST_HAL</GroupName>\n          <Files>')
    out += [file_xml(c['hal_drv'] + '/Src/' + f, 1) for f in sorted(os.listdir(src)) if f.endswith('.c')]
    out.append('          </Files>\n        </Group>')
    out.append('        <Group>\n          <GroupName>docs</GroupName>\n          <Files>')
    out.append(file_xml('docs/06_keil_and_offline_build.md', 5))
    out.append('          </Files>\n        </Group>')
    return '\n'.join(out)


def target_xml(name, c):
    defines = c['define'] + ',USE_HAL_DRIVER'
    DEVICE = c['device']
    return f'''    <Target>
      <TargetName>{name}</TargetName>
      <ToolsetNumber>0x4</ToolsetNumber>
      <ToolsetName>ARM-ADS</ToolsetName>
      <uAC6>1</uAC6>
      <TargetOption>
        <TargetCommonOption>
          <Device>{DEVICE}</Device>
          <Vendor>STMicroelectronics</Vendor>
          <PackID>{c['pack']}</PackID>
          <PackURL>http://www.keil.com/pack/</PackURL>
          <Cpu>{escape(c['cpu'])}</Cpu>
          <FlashUtilSpec></FlashUtilSpec>
          <StartupFile></StartupFile>
          <FlashDriverDll>{escape(flash_dll(c))}</FlashDriverDll>
          <DeviceId>0</DeviceId>
          <RegisterFile></RegisterFile>
          <SFDFile>$$Device:{DEVICE}${c['svd']}</SFDFile>
          <OutputDirectory>.\\Objects\\{name}\\</OutputDirectory>
          <OutputName>BatteryGuardian</OutputName>
          <CreateExecutable>1</CreateExecutable>
          <CreateLib>0</CreateLib>
          <CreateHexFile>1</CreateHexFile>
          <DebugInformation>1</DebugInformation>
          <BrowseInformation>1</BrowseInformation>
          <ListingPath>.\\Listings\\{name}\\</ListingPath>
          <HexFormatSelection>1</HexFormatSelection>
          <AfterMake>
            <RunUserProg1>1</RunUserProg1>
            <RunUserProg2>0</RunUserProg2>
            <UserProg1Name>fromelf --bin --output .\\Objects\\{name}\\BatteryGuardian.bin .\\Objects\\{name}\\BatteryGuardian.axf</UserProg1Name>
            <UserProg2Name></UserProg2Name>
          </AfterMake>
        </TargetCommonOption>
        <CommonProperty>
          <UseCPPCompiler>0</UseCPPCompiler>
          <RVCTCodeConst>0</RVCTCodeConst>
          <RVCTZI>0</RVCTZI>
          <RVCTOtherData>0</RVCTOtherData>
          <ModuleSelection>0</ModuleSelection>
          <IncludeInBuild>1</IncludeInBuild>
          <AlwaysBuild>0</AlwaysBuild>
          <GenerateAssemblyFile>0</GenerateAssemblyFile>
          <AssembleAssemblyFile>0</AssembleAssemblyFile>
          <PublicsOnly>0</PublicsOnly>
          <StopOnExitCode>3</StopOnExitCode>
          <CustomArgument></CustomArgument>
          <IncludeLibraryModules></IncludeLibraryModules>
          <ComprImg>1</ComprImg>
        </CommonProperty>
        <DllOption>
          <SimDllName>SARMCM3.DLL</SimDllName>
          <SimDllArguments> -REMAP -MPU</SimDllArguments>
          <SimDlgDll>DCM.DLL</SimDlgDll>
          <SimDlgDllArguments>{c['dlg']}</SimDlgDllArguments>
          <TargetDllName>SARMCM3.DLL</TargetDllName>
          <TargetDllArguments> -MPU</TargetDllArguments>
          <TargetDlgDll>TCM.DLL</TargetDlgDll>
          <TargetDlgDllArguments>{c['dlg']}</TargetDlgDllArguments>
        </DllOption>
        <TargetArmAds>
          <ArmAdsMisc>
            <useUlib>1</useUlib>
            <EndSel>0</EndSel>
            <uLtcg>0</uLtcg>
            <nSecure>0</nSecure>
            <RoSelD>3</RoSelD>
            <RwSelD>3</RwSelD>
            <CodeSel>0</CodeSel>
            <OptFeed>0</OptFeed>
            <NoZi1>0</NoZi1>
            <NoZi2>0</NoZi2>
            <NoZi3>0</NoZi3>
            <NoZi4>0</NoZi4>
            <NoZi5>0</NoZi5>
            <Ro1Chk>0</Ro1Chk>
            <Ro2Chk>0</Ro2Chk>
            <Ro3Chk>0</Ro3Chk>
            <Ir1Chk>1</Ir1Chk>
            <Ir2Chk>0</Ir2Chk>
            <Ra1Chk>0</Ra1Chk>
            <Ra2Chk>0</Ra2Chk>
            <Ra3Chk>0</Ra3Chk>
            <Im1Chk>1</Im1Chk>
            <Im2Chk>0</Im2Chk>
            <OnChipMemories>
              <IRAM>
                <Type>0</Type>
                <StartAddress>0x20000000</StartAddress>
                <Size>0x{c['sram']:X}</Size>
              </IRAM>
              <IROM>
                <Type>1</Type>
                <StartAddress>0x8000000</StartAddress>
                <Size>0x{c['flash']:X}</Size>
              </IROM>
            </OnChipMemories>
          </ArmAdsMisc>
          <Cads>
            <interw>1</interw>
            <Optim>3</Optim>
            <oTime>0</oTime>
            <SplitLS>0</SplitLS>
            <OneElfS>1</OneElfS>
            <Strict>0</Strict>
            <EnumInt>0</EnumInt>
            <PlainCh>0</PlainCh>
            <Ropi>0</Ropi>
            <Rwpi>0</Rwpi>
            <wLevel>3</wLevel>
            <uThumb>0</uThumb>
            <uSurpInc>0</uSurpInc>
            <uC99>0</uC99>
            <uGnu>0</uGnu>
            <useXO>0</useXO>
            <v6Lang>3</v6Lang>
            <v6LangP>0</v6LangP>
            <vShortEn>0</vShortEn>
            <vShortWch>0</vShortWch>
            <v6Lto>0</v6Lto>
            <v6WtE>0</v6WtE>
            <v6Rtti>0</v6Rtti>
            <VariousControls>
              <MiscControls>-Wno-unused-parameter</MiscControls>
              <Define>{defines}</Define>
              <Undefine></Undefine>
              <IncludePath>@@INC@@</IncludePath>
            </VariousControls>
          </Cads>
          <Aads>
            <interw>1</interw>
            <Ropi>0</Ropi>
            <Rwpi>0</Rwpi>
            <thumb>0</thumb>
            <SplitLS>0</SplitLS>
            <SwStkChk>0</SwStkChk>
            <NoWarn>0</NoWarn>
            <uSurpInc>0</uSurpInc>
            <useXO>0</useXO>
            <ClangAsOpt>4</ClangAsOpt>
            <VariousControls>
              <MiscControls></MiscControls>
              <Define></Define>
              <Undefine></Undefine>
              <IncludePath></IncludePath>
            </VariousControls>
          </Aads>
          <LDads>
            <umfTarg>0</umfTarg>
            <Ropi>0</Ropi>
            <Rwpi>0</Rwpi>
            <noStLib>0</noStLib>
            <RepFail>1</RepFail>
            <useFile>0</useFile>
            <TextAddressRange>0x08000000</TextAddressRange>
            <DataAddressRange>0x20000000</DataAddressRange>
            <pXoBase></pXoBase>
            <ScatterFile>.\\{c['sct']}</ScatterFile>
            <IncludeLibs></IncludeLibs>
            <IncludeLibsPath></IncludeLibsPath>
            <Misc>--map --info sizes --info totals --info unused --info stack --callgraph</Misc>
            <LinkerInputFile></LinkerInputFile>
            <DisabledWarnings></DisabledWarnings>
          </LDads>
        </TargetArmAds>
      </TargetOption>
      <Groups>
{groups_xml(c)}
      </Groups>
    </Target>'''




def scatter(c, code_size):
    return f"""; {c['sct']} -- Keil scatter file for {c['device']} (generated by tools/keil/gen_keil_project.py)
; The end of flash is NOT in the load region: it holds settings / statistics
; (see firmware/port/*/hal_*.c, hal_flash_bank_ptr).
LR_IROM1 0x08000000 0x{code_size:08X} {{
  ER_IROM1 0x08000000 0x{code_size:08X} {{
   *.o (RESET, +First)
   *(InRoot$$Sections)
   .ANY (+RO)
   .ANY (+XO)
  }}
  RW_IRAM1 0x20000000 0x{c['sram']:08X} {{
   .ANY (+RW +ZI)
  }}
}}
"""


def main():
    inc = ';'.join(rel(p) for p in INCLUDES)
    tx = []
    for c in TARGETS:
        x = target_xml(c['name'], c)
        x = x.replace('<IncludePath>' + escape(';'.join(rel(p) for p in []) ) + '</IncludePath>', '')
        x = x.replace('{INC}', '')
        x = x.replace('<IncludePath>' , '<IncludePath>', 1)
        tx.append(x.replace('@@INC@@', escape(';'.join([inc, rel(c['dev_inc']), rel(c['port_dir']),
                                                          rel(c['hal_drv'] + '/Inc')]))))
    xml = ('<?xml version="1.0" encoding="UTF-8" standalone="no" ?>\n'
           '<Project xmlns:xsi="http://www.w3.org/2001/XMLSchema-instance" '
           'xsi:noNamespaceSchemaLocation="project_projx.xsd">\n'
           '  <SchemaVersion>2.1</SchemaVersion>\n'
           '  <Header>### uVision Project, (C) Keil Software -- generated by tools/keil/gen_keil_project.py</Header>\n'
           '  <Targets>\n' + '\n'.join(tx) + '\n  </Targets>\n</Project>\n')
    os.makedirs(KEIL, exist_ok=True)
    out = os.path.join(KEIL, 'BatteryGuardian.uvprojx')
    with open(out, 'w', encoding='utf-8', newline='\r\n') as f:
        f.write(xml)
    with open(os.path.join(KEIL, F103['sct']), 'w', newline='\r\n') as f:
        f.write(scatter(F103, 0xF000))           # 60 KB code, last 4 KB data
    with open(os.path.join(KEIL, F429['sct']), 'w', newline='\r\n') as f:
        f.write(scatter(F429, 0xC0000))          # 768 KB code, sectors 10/11 data
    print('wrote %s and 2 scatter files' % out)


if __name__ == '__main__':
    sys.exit(main())
