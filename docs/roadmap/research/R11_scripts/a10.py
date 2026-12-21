# gas led by a glass tube, through a stopper, into another flask's liquid. Both are conical flasks on the same row: an axis
# (column + 1.5) squares along, a floor (30 - row - 5) squares up, a square 3.404 cm. (My first tube took a square for
# 3.19 cm and ended under a beaker's floor: it carried nothing, and the engine was not at fault.)
from a0 import *
Bi='sodium_bicarbonate'; q=3.404255; C2='carbon_dioxide'
def tube(t,c,*extra,g=1.5,n=.05):
    ax=19.5*q; bx=32.5*q; lo=2*q
    it=[V('b','conical_flask',250,[18,23],{'water':50,HCl:(n,)}),jar('j',10,Bi,g,20),dict(id='st',kind='stopper',wall='latex',wall_g=8,hold_n=30,loss=.1),V('d','conical_flask',250,[31,23],{'water':100,**c})]
    s=[dict(do='tubing',id='u',bore_mm=5,path=[[ax,lo+7.2],[ax,lo+20],[bx,lo+20],[bx,lo+1.3]]),stir('b'),stir('d'),tip('j','b',Bi),dict(do='attach',item='st',to='b')]
    run('a led into '+t,it,s+sum([W(w)+R('d','ph',C2+'.g',*extra)+R('b',Bi+'.g') for w in(60,120,120,300,600)],[]))
tube('water',{}); tube('lye',{NaOH:(.05,)},'carbonate_ion.mol')
tube('limewater',{'calcium_hydroxide_aq':(.0015,)},Ch+'.g','lightness'); tube('limewater, more gas',{'calcium_hydroxide_aq':(.0015,)},Ch+'.g','lightness',g=4)
tube('calcium water',{'calcium_chloride_aq':(.0015,)},Ch+'.g')
end()
