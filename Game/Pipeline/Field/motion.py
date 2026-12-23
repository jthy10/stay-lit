# Retarget CMU BVH in the actor's moving coordinate frame.
import numpy as np,os,math,struct
root=os.path.dirname(os.path.abspath(__file__))
def solve(name):
 lines=open(os.path.join(root,name+'.bvh')).read().splitlines()
 parents={}; offsets={}; stack=[]; joints=[]
 for i,line in enumerate(lines):
  w=line.strip().split()
  if not w:continue
  if w[0] in ['ROOT','JOINT','End']:
   bone=w[1];parents[bone]=stack[-1] if stack else None
  if w[0]=='{':stack.append(bone)
  if w[0]=='}':stack.pop()
  if w[0]=='OFFSET':offsets[stack[-1]]=np.array(list(map(float,w[1:])))
  if w[0]=='CHANNELS':joints.append(bone)
  if w[0]=='MOTION':break
 motion=np.loadtxt(lines[i+3:])[2::4]
 def rotate(a,axis):
  c,s=np.cos(a),np.sin(a)
  p,q=(axis+1)%3,(axis+2)%3
  r=np.zeros((len(a),3,3));r[:,axis,axis]=1;r[:,p,p]=r[:,q,q]=c;r[:,p,q]=-s;r[:,q,p]=s
  return r
 P={};R={}
 for j,b in enumerate(joints):
  z,y,x=np.radians(motion[:,3+j*3:6+j*3]).T
  m=rotate(z,2)@rotate(y,1)@rotate(x,0)
  if j==0:P[b]=motion[:,:3];R[b]=m
  else:
   parent=parents[b]
   P[b]=P[parent]+R[parent]@offsets[b]
   R[b]=R[parent]@m
 def norm(v):return v/np.maximum(1e-6,np.linalg.norm(v,axis=1)[:,None])
 up=np.tile([0.,1.,0.],(len(motion),1))
 side=P['LeftUpLeg']-P['RightUpLeg']+P['LeftArm']-P['RightArm'];side[:,1]=0
 side=norm(side)
 front=np.cross(side,up)
 basis=np.stack([front,-side,up],axis=1)
 def vector(a,b):
  return np.einsum('ijk,ik->ij',basis,norm(P[b]-P[a]))
 def pitch(a,b):
  x,y,z=vector(a,b).T
  return np.degrees(np.arctan2(x,-z))
 def roll(a,b):
  x,y,z=vector(a,b).T
  return np.degrees(np.arcsin(-y))
 torso=vector('Hips','Neck')
 lean=-np.degrees(np.arctan2(torso[:,0],torso[:,2]))
 tilt=np.degrees(np.arcsin(torso[:,1]))
 facing=vector('RightArm','LeftArm')
 yaw=np.degrees(np.arctan2(facing[:,0],-facing[:,1]))
 head=vector('Neck','Head')
 neck=-np.degrees(np.arctan2(head[:,0],head[:,2]))-lean
 bounce=(motion[:,1]-np.median(motion[:,1]))*5.2
 values=[bounce,lean,yaw,tilt,neck]
 for s in ['Left','Right']:
  leg=pitch(s+'UpLeg',s+'Leg')
  knee=pitch(s+'Leg',s+'Foot')-leg
  arm=pitch(s+'Arm',s+'ForeArm')
  elbow=pitch(s+'ForeArm',s+'Hand')-arm
  values.extend([leg,knee,roll(s+'UpLeg',s+'Leg'),arm-lean,elbow,roll(s+'Arm',s+'ForeArm')])
 A=np.stack(values,axis=1)
 A[:,1:]=(A[:,1:]+180)%360-180
 print('DATA',name,len(A),np.round(A[::55,:],1).tolist()[:4])
 # Find two matching phases of a walking cycle away from the T pose and the turns.
 best=None
 for i in range(25,len(A)-90,2):
  for length in range(44,min(149,len(A)-i-5)):
   vel=np.linalg.norm(motion[i+length,[0,2]]-motion[i,[0,2]])/length
   if vel<.07:continue
   score=np.mean((A[i-3:i+4]-A[i+length-3:i+length+4])**2)-vel*12
   if best is None or score<best[0]:best=(score,i,length)
 if not best:best=(0,35,110)
 score,start,count=best;A=A[start:start+count]
 print('CHOSEN',name,best,np.round(A.mean(axis=0),1))
 A[:,0]-=A[:,0].mean()
 A[:,1]-=A[:,1].mean()+13
 A[:,4]-=A[:,4].mean()-10
 A[:,2:4]-=A[:,2:4].mean(axis=0)
 for j in (5,11):
  A[:,j+1]=np.clip(A[:,j+1],-92,2)
  A[:,j+3]=np.clip(A[:,j+3],-38,110)
  A[:,j+4]=np.clip(A[:,j+4],0,93)
  A[:,j+5]=np.clip(A[:,j+5],-43,43)
 return (A+np.roll(A,1,axis=0)*.5+np.roll(A,-1,axis=0)*.5)/2
with open(os.path.join(root,'Gait.bin'),'wb') as f:
 for n in ['104_41','104_42','120_22']:
  a=solve(n)
  f.write(struct.pack('<i',len(a)));f.write(a.astype('<f4').tobytes())
