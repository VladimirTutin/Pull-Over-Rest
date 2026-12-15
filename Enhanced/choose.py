import sys
from pathlib import Path
from tkinter import Tk,filedialog
from generate import main

root=Tk()
root.withdraw()
paths=[]
for filename in ('levels.rpf','PullOverRest.asi'):
    file=filedialog.askopenfilename(title='Select '+filename,filetypes=[(filename,filename)])
    if not file:
        sys.exit(0)
    paths.append(str(Path(file).parent))
root.destroy()
sys.argv[1:]=paths
main()
