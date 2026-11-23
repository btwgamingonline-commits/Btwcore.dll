#version 120
/* Eye-centred native cloud geometry, including arbitrary NIF child transforms.
 * Native camera inverse rotation restores a world ray after ModelView. */
uniform vec4 btwCloudViewRight;
uniform vec4 btwCloudViewUp;
uniform vec4 btwCloudViewBack;
varying vec3 btwWorldRay;
varying float btwHorizon;
void main(){
    vec3 eyeRay=(gl_ModelViewMatrix*gl_Vertex).xyz;
    btwWorldRay=btwCloudViewRight.xyz*eyeRay.x+btwCloudViewUp.xyz*eyeRay.y+btwCloudViewBack.xyz*eyeRay.z;
    btwHorizon=gl_Color.a;
    gl_Position=ftransform();
}
