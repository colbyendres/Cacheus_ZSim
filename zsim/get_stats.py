import os
import pandas as pd

def parse_zsim_file(filepath):
    """Parse a zsim.out file and extract required values."""
    values = {
        'cycles': None,
        'cCycles': None,
        'instrs': None,
        'mGETS': None,
        'mGETXIM': None,
        'mGETXSM': None
    }
    
    try:
        with open(filepath, 'r') as f:
            lines = f.readlines()
            
            westmere_found = False
            l3_found = False
            
            for line in lines:
                line = line.strip()
                
                # Check for westmere section
                if not westmere_found and 'westmere:' in line:
                    westmere_found = True
                    continue
                    
                # Check for l3 section
                if not l3_found and 'l3:' in line:
                    l3_found = True
                    continue
                    
                # Parse westmere values
                if westmere_found and not all(k in values and values[k] is not None for k in ['cycles', 'cCycles', 'instrs']):
                    for key in ['cycles', 'cCycles', 'instrs']:
                        if f'{key}:' in line:
                            try:
                                values[key] = int(line.split('#')[0].split(':')[-1].strip())
                            except (ValueError, IndexError):
                                continue
                                
                # Parse l3 values
                if l3_found and not all(k in values and values[k] is not None for k in ['mGETS', 'mGETXIM', 'mGETXSM']):
                    for key in ['mGETS', 'mGETXIM', 'mGETXSM']:
                        if f'{key}:' in line:
                            try:
                                values[key] = int(line.split('#')[0].split(':')[-1].strip())
                            except (ValueError, IndexError):
                                continue
                                
                # Break if all values are found
                if all(v is not None for v in values.values()):
                    break
                    
    except FileNotFoundError:
        print(f"File not found: {filepath}")
        return values
    except Exception as e:
        print(f"Error processing {filepath}: {str(e)}")
        return values
        
    return values

def generate_excel(folder_name, policies, benchmarks):
    """Generate an Excel file with parsed zsim.out data."""
    data = []
    
    for policy in policies:
        for benchmark in benchmarks:
            # Try all possible filepath formats
            filepath1 = os.path.join(folder_name, f'cacheus_{policy}', benchmark, 'zsim.out')
            filepath2 = os.path.join(folder_name, f'cacheus_{policy}', f'{benchmark}_8c_simlarge', 'zsim.out')
            filepath3 = os.path.join(folder_name, policy, benchmark, 'zsim.out')
            filepath4 = os.path.join(folder_name, policy, f'{benchmark}_8c_simlarge', 'zsim.out')
            
            # Check which filepath exists
            if os.path.exists(filepath1):
                filepath = filepath1
            elif os.path.exists(filepath2):
                filepath = filepath2
            elif os.path.exists(filepath3):
                filepath = filepath3
            elif os.path.exists(filepath4):
                filepath = filepath4
            else:
                print(f"No valid file found for {policy}/{benchmark}")
                continue

            values = parse_zsim_file(filepath)
            
            # Calculate derived metrics
            total_cycles = (values['cycles'] + values['cCycles']) if (values['cycles'] is not None and values['cCycles'] is not None) else None
            ipc = (values['instrs'] / total_cycles) if (total_cycles is not None and total_cycles != 0 and values['instrs'] is not None) else None
            mkpi = (1000 * (values['mGETS'] + values['mGETXIM'] + values['mGETXSM']) / values['instrs']) if (values['instrs'] is not None and values['instrs'] != 0 and all(v is not None for v in [values['mGETS'], values['mGETXIM'], values['mGETXSM']])) else None
            
            data.append({
                'Policy': policy,
                'Benchmark': benchmark,
                'Cycles': values['cycles'],
                'cCycles': values['cCycles'],
                'Instrs': values['instrs'],
                'mGETS': values['mGETS'],
                'mGETXIM': values['mGETXIM'],
                'mGETXSM': values['mGETXSM'],
                'totalCycles': total_cycles,
                'IPC': ipc,
                'MKPI': mkpi
            })
                
    # Create DataFrame
    df = pd.DataFrame(data)
    
    # Save to Excel
    output_file = os.path.join(folder_name, 'zsim_results.xlsx')
    try:
        df.to_excel(output_file, index=False)
        print(f"Excel file saved: {output_file}")
    except Exception as e:
        print(f"Error saving Excel file: {str(e)}")

if __name__ == "__main__":
    folder_name = 'outputs'
    policies = ['LRU', 'LFU', 'SRRIP', 'LRU_RANDOM', 'LFU_RANDOM', 'LRUSR_LFUCR', 'LRUSR_LFU', 
                'LRUSR_RANDOM', 'LRU_LFUCR', 'LFUCR_RANDOM', 'LRU_LFU']
    benchmarks = ['blackscholes', 'bodytrack', 'bzip2', 'cactusADM', 'calculix', 
                  'canneal', 'fluidanimate', 'gcc', 'hmmer', 
                  'lbm', 'libquantum', 'mcf', 'namd', 'sjeng', 'soplex', 
                  'streamcluster', 'swaptions', 'x264']
    
    generate_excel(folder_name, policies, benchmarks)