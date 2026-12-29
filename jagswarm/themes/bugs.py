"""Theme 1: space bugs. Left halves of 16 x 16 drawings, head up; the right half is the mirror image. '.' = see-through."""
COLOURS = {'R': (240, 40, 30), 'Y': (255, 224, 40), 'W': (255, 255, 255), 'B': (40, 90, 255), 'C': (90, 230, 255), 'G': (60, 210, 70),
           'P': (190, 60, 240), 'M': (120, 30, 170), 'O': (255, 130, 20), 'D': (150, 60, 10), 'S': (150, 160, 180)}
STARS = [(90, 90, 110), (150, 150, 180), (255, 255, 255), (120, 160, 255), (255, 200, 150)]
BEETLE = ['''......Y. .....Y.. ......GG .Y...GGG ..Y.GRGG ...YGGGG ....OOOO .YYOODOO ...OOOOO ..YODOOD .Y.OOOOO Y...OODO ...YOOOO ..Y..OOO .Y....OO ........''',
          '''.....Y.. ......Y. ......GG .....GGG .YY.GRGG ...YGGGG ....OOOO ..YOODOO .Y.OOOOO Y.YODOOD .Y.OOOOO ....OODO ..YYOOOO .Y...OOO ......OO ........''']
WASP = ['''.....M.. ......M. ......YY .....YRY CC...YYY CCCC..YY .CCCCCMM ..CCCCYY ...CCCMM .....CYY ......MM ......YY .......M .......Y .......W ........''',
        '''......M. .....M.. ......YY .....YRY .....YYY ......YY ...CCCMM ..CCCCYY .CCCCCMM CCCC.CYY CC....MM ......YY .......M .......Y .......W ........''']
QUEEN = ['''...Y..Y. ...YY.YY ...YYYYY ....PPPP P..PPWPP PP.PPRPP .PPPPPPP CCCPPPPP CCCCPPYP .CCCCPPY ..CCCPPP P..CPPYP .P..PPPY ..PPPPPP ......PP .......P''',
         '''...Y..Y. ...YY.YY ...YYYYY ....PPPP ...PPWPP P..PPRPP PPPPPPPP ..CPPPPP .CCCPPYP CCCCCPPY CCCCCPPP .C.CPPYP ..P.PPPY .P.PPPPP ......PP .......P''']
SHIP = ['''.......W .......W .......W ......WW ......WB ......WB R.....WB W....WWB W...WWWW W..WWRWW WWWWWRWW WWWWRRWW WWW.RRWW WW...SWW W....Y.S .......Y''',
        '''.......W .......W .......W ......WW ......WB ......WB R.....WB W....WWB W...WWWW W..WWRWW WWWWWRWW WWWWRRWW WWW.RRWW WW...SWW W....O.S .....Y.O''']
ICON = '....W ....W ...WB ...WB R..WW W.WWW WWWRW WWRRW W.WSW ....Y'             # a ship in reserve, 10 x 10
BIG = {'light': (255, 255, 255), 'mid': (196, 204, 222), 'dark': (120, 130, 158), 'red': (240, 40, 30), 'glass': (40, 90, 255),
       'shine': (150, 225, 255), 'fire': [(255, 130, 20), (255, 224, 40), (255, 255, 255)]}        # the ship that flies by on the title
SHOT = '''........ ........ ........ ........ .......W .......W .......C .......C .......C .......C .......B .......B ........ ........ ........ ........'''
ENEMY_SHOT = '''........ ........ ........ ........ ........ ........ ......RO .....ROY .....ROY ......RO ........ ........ ........ ........ ........ ........'''
HURT = {'P': 'B', 'M': 'B', 'Y': 'O'}              # the queen after her first hit
CAPTIVE = {'W': 'R', 'R': 'W', 'B': 'Y', 'S': 'D'}               # a captured ship
BEAM = [(90, 230, 255), (40, 90, 255), (190, 60, 240)]
LOGO = ((255, 240, 120), (240, 60, 20), (90, 10, 60))

BOSS = {'dark': (60, 10, 60), 'body': (170, 40, 190), 'ring': (255, 200, 40), 'chest': (120, 30, 160), 'head': (200, 50, 120), 'shine': (240, 170, 255),
        'wing': (90, 200, 240), 'vein': (170, 235, 255), 'leg': (230, 120, 30), 'eye': (90, 240, 90), 'pupil': (10, 60, 20), 'white': (255, 255, 255),
        'crown': (255, 220, 50)}
