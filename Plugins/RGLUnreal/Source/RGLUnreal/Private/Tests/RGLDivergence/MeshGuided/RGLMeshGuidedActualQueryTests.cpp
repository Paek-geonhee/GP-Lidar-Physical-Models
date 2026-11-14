#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Misc/ScopeLock.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "HAL/FileManager.h"
#include "Misc/Paths.h"
#include "Algo/Reverse.h"
#include "RGLUnrealModule.h"
#include "RGLDivergenceRuntime.h" // main's current uncommitted common adapter
#include "RGLCoordinateConverter.h"
#include "RGLDivergence/RGLDivergenceOptimization.h"

namespace RGLMeshActualRetest
{
bool Check(FAutomationTestBase& Test,rgl_status_t Status,const TCHAR* Operation)
{
    if(Status==RGL_SUCCESS) return true;
    const char* Error=nullptr; rgl_get_last_error_string(&Error);
    Test.AddError(FString::Printf(TEXT("%s: %s"),Operation,Error?UTF8_TO_TCHAR(Error):TEXT("RGL error"))); return false;
}
void Write(FArchive& File,const FString& Text)
{ FTCHARToUTF8 Data(*Text); File.Serialize((void*)Data.Get(),Data.Length()); File.Flush(); }
struct FFixture
{
    TArray<rgl_mesh_t> Meshes; TArray<rgl_entity_t> Entities;
    ~FFixture() { for(auto E:Entities) if(E) rgl_entity_destroy(E); for(auto M:Meshes) if(M) rgl_mesh_destroy(M); }
    bool Add(FAutomationTestBase& Test,FRGLDivergenceSceneSnapshot& Scene,int32 Id,int32 Grid,
        double Y0,double Y1,double Z0,double Z1,const FTransform& Transform,bool Reverse,bool bWideRear=false)
    {
        TArray<FVector> Vertices; TArray<rgl_vec3f> NativeVertices; TArray<rgl_vec3i> Indices;
        for(int32 Y=0;Y<=Grid;++Y) for(int32 Z=0;Z<=Grid;++Z)
        {
            const FVector P(0,FMath::Lerp(Y0,Y1,double(Y)/Grid),FMath::Lerp(Z0,Z1,double(Z)/Grid));
            Vertices.Add(P); NativeVertices.Add(FRGLCoordinateConverter::Position(FVector3f(P)));
        }
        for(int32 Y=0;Y<Grid;++Y) for(int32 Z=0;Z<Grid;++Z)
        {
            const int32 A=Y*(Grid+1)+Z,B=(Y+1)*(Grid+1)+Z,C=B+1,D=A+1;
            Indices.Add({{A,B,C}}); Indices.Add({{A,C,D}});
        }
        if (bWideRear)
        {
            const int32 A = Vertices.Num();
            for (const FVector& P : {FVector(200,-20,-20), FVector(200,20,-20), FVector(200,20,20), FVector(200,-20,20)})
            {
                Vertices.Add(P);
                NativeVertices.Add(FRGLCoordinateConverter::Position(FVector3f(P)));
            }
            Indices.Add({{A,A+1,A+2}});
            Indices.Add({{A,A+2,A+3}});
        }
        if(Reverse) Algo::Reverse(Indices);
        TArray<FMeshGuidedTriangle> Triangles;
        for(const auto& T:Indices) Triangles.Add({Vertices[T.value[0]],Vertices[T.value[1]],Vertices[T.value[2]]});
        auto BVH=MakeShared<FMeshGuidedMesh,ESPMode::ThreadSafe>();
        if(!Test.TestTrue(TEXT("build immutable matching topology"),FRGLMeshGuided::Build(Triangles,uint64(Id),*BVH))) return false;
        rgl_mesh_t Mesh=nullptr; rgl_entity_t Entity=nullptr;
        if(!Check(Test,rgl_mesh_create(&Mesh,NativeVertices.GetData(),NativeVertices.Num(),Indices.GetData(),Indices.Num()),TEXT("mesh create"))) return false;
        Meshes.Add(Mesh);
        if(!Check(Test,rgl_entity_create(&Entity,nullptr,Mesh),TEXT("entity create"))) return false;
        Entities.Add(Entity);
        const auto NativeTransform=FRGLCoordinateConverter::Transform(Transform);
        if(!Check(Test,rgl_entity_set_id(Entity,Id),TEXT("entity id")) ||
           !Check(Test,rgl_entity_set_transform(Entity,&NativeTransform),TEXT("entity transform"))) return false;
        FRGLDivergenceEntitySnapshot E; E.LocalToWorld=Transform; E.Mesh=BVH; E.MeshAssetPath=TEXT("transient-fixture");
        Scene.Entities.Add(Id,MoveTemp(E)); return true;
    }
};
struct FGraph
{
    rgl_node_t Rays=nullptr,Ranges=nullptr,Trace=nullptr,Yield=nullptr;
    ~FGraph() { for(auto N:{Rays,Ranges,Trace,Yield}) { bool Alive=false; if(N && rgl_node_is_alive(N,&Alive)==RGL_SUCCESS && Alive) rgl_graph_destroy(N); } }
};
struct FNativeResult
{
    int32 Hits=0,Count=0; float FirstDistance=0; int32 FirstEntity=INDEX_NONE;
    TArray<float> Distance,Intensity; TArray<int32> Hit,Entity; TArray<rgl_vec3f> XYZ; TArray<uint8> ReturnType;
};
bool DirectNative(FAutomationTestBase& Test,const FRGLDivergenceRay& Ray,ERGLLidarReturnMode Mode,FNativeResult& Out)
{
    FGraph G;
    const rgl_field_t Fields[]={RGL_FIELD_DISTANCE_F32,RGL_FIELD_IS_HIT_I32,RGL_FIELD_ENTITY_ID_I32,RGL_FIELD_RAY_IDX_U32,RGL_FIELD_XYZ_VEC3_F32,RGL_FIELD_INTENSITY_F32,RGL_FIELD_RETURN_TYPE_U8};
    const float Horizontal=FMath::DegreesToRadians(static_cast<float>(Ray.Settings.HorizontalDegrees));
    const float Vertical=FMath::DegreesToRadians(static_cast<float>(Ray.Settings.VerticalDegrees));
    if(!Check(Test,rgl_node_rays_from_mat3x4f(&G.Rays,&Ray.Pose,1),TEXT("native rays")) ||
       !Check(Test,rgl_node_rays_set_range(&G.Ranges,&Ray.Range,1),TEXT("native range")) ||
       !Check(Test,rgl_node_raytrace(&G.Trace,nullptr),TEXT("native trace")) ||
       !Check(Test,rgl_node_raytrace_configure_beam_divergence(G.Trace,Horizontal,Vertical),TEXT("native divergence")) ||
       !Check(Test,rgl_node_raytrace_configure_default_intensity(G.Trace,100.f),TEXT("native intensity")) ||
       !Check(Test,rgl_node_raytrace_configure_reflectivity_alpha(G.Trace,.1f),TEXT("native reflectivity")) ||
       !Check(Test,rgl_node_raytrace_configure_return_mode(G.Trace,RGLLidarReturnMode::ToNative(Mode)),TEXT("native return")) ||
       !Check(Test,rgl_node_points_yield(&G.Yield,Fields,UE_ARRAY_COUNT(Fields)),TEXT("native yield")) ||
       !Check(Test,rgl_graph_node_add_child(G.Rays,G.Ranges),TEXT("native link range")) ||
       !Check(Test,rgl_graph_node_add_child(G.Ranges,G.Trace),TEXT("native link trace")) ||
       !Check(Test,rgl_graph_node_add_child(G.Trace,G.Yield),TEXT("native link yield")) ||
       !Check(Test,rgl_graph_run(G.Rays),TEXT("native run"))) return false;
    int32 Count=0,Bytes=0;
    if(!Check(Test,rgl_graph_get_result_size(G.Yield,Fields[0],&Count,&Bytes),TEXT("native count"))) return false;
    const int32 Expected=RGLLidarReturnMode::IsDual(Mode)?2:1;
    if(!Test.TestEqual(TEXT("native slot count"),Count,Expected)) return false;
    TArray<uint32> Index; Out.Distance.SetNum(Count);Out.Intensity.SetNum(Count);Out.Hit.SetNum(Count);Out.Entity.SetNum(Count);Out.XYZ.SetNum(Count);Out.ReturnType.SetNum(Count);Index.SetNum(Count);
    if(!Check(Test,rgl_graph_get_result_data(G.Yield,Fields[0],Out.Distance.GetData()),TEXT("native distance")) ||
       !Check(Test,rgl_graph_get_result_data(G.Yield,Fields[1],Out.Hit.GetData()),TEXT("native hit")) ||
       !Check(Test,rgl_graph_get_result_data(G.Yield,Fields[2],Out.Entity.GetData()),TEXT("native entity")) ||
       !Check(Test,rgl_graph_get_result_data(G.Yield,Fields[3],Index.GetData()),TEXT("native index")) ||
       !Check(Test,rgl_graph_get_result_data(G.Yield,Fields[4],Out.XYZ.GetData()),TEXT("native xyz")) ||
       !Check(Test,rgl_graph_get_result_data(G.Yield,Fields[5],Out.Intensity.GetData()),TEXT("native intensity")) ||
       !Check(Test,rgl_graph_get_result_data(G.Yield,Fields[6],Out.ReturnType.GetData()),TEXT("native return type"))) return false;
    Out.Count=Count;
    for(int32 I=0;I<Count;++I)
    {
        if(!Test.TestEqual(TEXT("native original ray index"),Index[I],uint32(0))) return false;
        if(Out.Hit[I]) { ++Out.Hits; if(Out.Hits==1) {Out.FirstDistance=Out.Distance[I];Out.FirstEntity=Out.Entity[I];} }
    }
    return true;
}
}

static bool RunDivergenceGeometry(FAutomationTestBase& Test,bool NativeReference,EMeshGuidedPath MeshPath=EMeshGuidedPath::Legacy)
{
    using namespace RGLMeshActualRetest;
    FString Directory; FParse::Value(FCommandLine::Get(),TEXT("RGLDvgRetestRaw="),Directory);
    if(!Test.TestTrue(TEXT("existing unique retest raw directory required"),!Directory.IsEmpty() && IFileManager::Get().DirectoryExists(*Directory))) return false;
    const TCHAR* Prefix=NativeReference?TEXT("native-geometry"):MeshPath==EMeshGuidedPath::FrustumMask?TEXT("mesh-frustum"):MeshPath==EMeshGuidedPath::EllipticalCone?TEXT("mesh-cone"):TEXT("mesh-actual");
    const FString Path=Directory/(FString(Prefix)+TEXT("-query.csv"));
    TUniquePtr<FArchive> Csv(IFileManager::Get().CreateFileWriter(*Path,FILEWRITE_NoReplaceExisting));
    if(!Test.TestTrue(TEXT("new CSV required; existing result is never overwritten"),Csv.IsValid())) return false;
    const FString DetailPath=Directory/(FString(Prefix)+TEXT("-samples.csv"));
    TUniquePtr<FArchive> Detail(IFileManager::Get().CreateFileWriter(*DetailPath,FILEWRITE_NoReplaceExisting));
    if(!Test.TestTrue(TEXT("new sample CSV required"),Detail.IsValid())) return false;
    Write(*Csv,TEXT("fixture,mode,native_slots,native_hits,native_first_m,native_entity,cpu_raw,cpu_hits,other_entity_hits,cpu_returns,cpu_proposals,plane_max_residual_m,center_miss\n"));
    Write(*Detail,TEXT("fixture,mode,path,sample_or_slot,return_type,hit,entity,distance_m,intensity,x_m,y_m,z_m,target_x_cm,target_y_cm,target_z_cm,triangle,mesh_generation\n"));
    if(!Test.TestTrue(TEXT("native library"),FRGLUnrealModule::Get().EnsureNativeLibraryLoaded())) return false;
    FScopeLock Lock(&RGLNativeMutex());
    const ERGLLidarReturnMode Modes[]={ERGLLidarReturnMode::First,ERGLLidarReturnMode::Last,ERGLLidarReturnMode::Second,ERGLLidarReturnMode::Strongest,ERGLLidarReturnMode::FirstLast,ERGLLidarReturnMode::FirstSecond,ERGLLidarReturnMode::FirstStrongest,ERGLLidarReturnMode::LastStrongest,ERGLLidarReturnMode::StrongestSecondStrongest};
    FRGLDivergenceRay Ray; Ray.Capture.StableSensorId=FGuid(1,2,3,4); Ray.Capture.SensorId=41; Ray.Capture.Sequence=7; Ray.LocalRayIndex=0;
    Ray.Pose={{{0,0,1,0},{1,0,0,0},{0,1,0,0}}}; Ray.Range={{.01f,100.f}};
    Ray.Settings.Method=NativeReference?ERGLDivergenceMethod::NativeReference:ERGLDivergenceMethod::MeshGuided;Ray.Settings.bNativeReturnCompatibility=NativeReference;Ray.Settings.bNativeCenterAxisOutput=NativeReference;Ray.Settings.HorizontalDegrees=Ray.Settings.VerticalDegrees=.15;Ray.Settings.MaxSupplementalSamples=57;
    Ray.Settings.MeshPath=MeshPath;
    FRGLDivergenceNativeNoise Noise;
    for(int32 Case=0;Case<7;++Case)
    {
        FFixture Fixture; FRGLDivergenceSceneSnapshot Scene;Scene.LiveGeneration=RGLSceneGeneration();Scene.Generation=Scene.LiveGeneration->load();
        const bool Miss=Case==1, TwoEntity=Case==4, Rotated=Case==3, Empty=Case==5, Grazing=Case==6;
        const int32 Grid=Case>=2 && Case<=3?8:1;
        const FTransform Transform(Grazing?FRotator(0,84.2894,0):(Rotated?FRotator(0,20,0):FRotator::ZeroRotator),FVector(1000,0,0),Rotated?FVector(1,2,.5):FVector::OneVector);
        // Local UE cm. The center-miss rectangle intersects a native ring at y approximately -0.873 cm.
        if(!Empty && !Fixture.Add(Test,Scene,190001,Grid,Miss?-1.1:-10,Miss?-.7:(TwoEntity?.1:10),Miss?-.2:-10,Miss?.2:10,Transform,Case==3)) return false;
        if(TwoEntity && !Fixture.Add(Test,Scene,190002,1,.3,1.2,-10,10,FTransform(FQuat::Identity,FVector(1200,0,0)),false)) return false;
        const TCHAR* Names[]={TEXT("plane_2tri"),TEXT("center_miss"),TEXT("plane_128tri"),TEXT("reverse_scaled_rotated"),TEXT("two_entities"),TEXT("empty_scene"),TEXT("grazing")};
        const FVector PlanePoint=Transform.GetTranslation()*.01; const FVector PlaneNormal=Transform.TransformVectorNoScale(FVector::ForwardVector).GetSafeNormal();
        for(const auto Mode:Modes)
        {
            if(MeshPath==EMeshGuidedPath::EllipticalCone && Mode!=ERGLLidarReturnMode::First && Mode!=ERGLLidarReturnMode::Last) continue;
            Ray.Settings.ReturnMode=Mode; FNativeResult Native;
            if(!DirectNative(Test,Ray,Mode,Native)) return false;
            for(int32 I=0;I<Native.Count;++I)
                Write(*Detail,FString::Printf(TEXT("%s,%d,native,%d,%d,%d,%d,%.9g,%.9g,%.9g,%.9g,%.9g,,,,,\n"),Names[Case],(int32)Mode,I,(int32)Native.ReturnType[I],Native.Hit[I],Native.Entity[I],Native.Distance[I],Native.Intensity[I],Native.XYZ[I].value[0],Native.XYZ[I].value[1],Native.XYZ[I].value[2]));
            FRGLDivergenceExecution Result; TArray<FRGLDivergenceRay> Rays={Ray};
            if(!Test.TestTrue(FString::Printf(TEXT("mesh actual query: %s"),*Result.Error),FRGLDivergenceRuntime::Execute(Rays,Scene,Noise,Result))) return false;
            int32 HitCount=0,Proposals=0,OtherEntityHits=0; double MaxResidual=0; bool CenterMiss=false;
            float MinDistance=TNumericLimits<float>::Max(),MaxDistance=0,MaxIntensity=-TNumericLimits<float>::Max();
            for(const auto& H:Result.RawSamples)
            {
                if(H.Key.SampleIndex==0) CenterMiss=!H.bHit;
                Write(*Detail,FString::Printf(TEXT("%s,%d,cpu_raw,%d,-1,%d,%d,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%d,%llu\n"),Names[Case],(int32)Mode,H.Key.SampleIndex,H.bHit?1:0,H.EntityId,H.DistanceMeters,H.Intensity,H.ActualWorldMeters.value[0],H.ActualWorldMeters.value[1],H.ActualWorldMeters.value[2],H.TargetWorldCm.X,H.TargetWorldCm.Y,H.TargetWorldCm.Z,H.TargetTriangleIndex,H.TargetMeshGeneration));
                if(H.Key.SampleIndex>0 && !NativeReference)
                {
                    ++Proposals;
                    const FVector Local=Transform.InverseTransformPosition(H.TargetWorldCm);
                    Test.TestTrue(TEXT("proposal lies within 0.01cm of anchor mesh plane"),FMath::Abs(Local.X)<=.01);
                    Test.TestTrue(TEXT("proposal preserves triangle provenance"),H.TargetMeshGeneration==190001 && H.TargetTriangleIndex>=0 && H.TargetTriangleIndex<2*Grid*Grid);
                }
                if(!Test.TestTrue(TEXT("capture key is exact"),H.Key.SensorId==41 && H.Key.StableSensorId==Ray.Capture.StableSensorId && H.Key.CaptureSequence==7 && H.Key.LocalRayIndex==0)) return false;
                if(!H.bHit) continue; ++HitCount;
                MinDistance=FMath::Min(MinDistance,H.DistanceMeters);MaxDistance=FMath::Max(MaxDistance,H.DistanceMeters);MaxIntensity=FMath::Max(MaxIntensity,H.Intensity);
                if(H.EntityId==190001)
                {
                    const FVector World(H.ActualWorldMeters.value[0],-H.ActualWorldMeters.value[1],H.ActualWorldMeters.value[2]);
                    const double Residual=FMath::Abs(FVector::DotProduct(World-PlanePoint,PlaneNormal));MaxResidual=FMath::Max(MaxResidual,Residual);
                    Test.TestTrue(TEXT("actual hit on analytic plane <=1mm"),Residual<=.001);
                }
                else {if(H.EntityId==190002) ++OtherEntityHits; Test.TestTrue(TEXT("actual hit belongs to fixture entity"),TwoEntity && H.EntityId==190002);}
            }
            for(const auto& Ret:Result.Returns)
            {
                Test.TestTrue(TEXT("returned candidate came from real hit"),Ret.Candidate.bHit && Result.RawSamples.ContainsByPredicate([&](const FRGLDivergenceHit& H){return H.bHit && H.Key.SampleIndex==Ret.Candidate.Key.SampleIndex;}));
                const auto& H=Ret.Candidate;
                Write(*Detail,FString::Printf(TEXT("%s,%d,cpu_selected,%d,%d,1,%d,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%d,%llu\n"),Names[Case],(int32)Mode,H.Key.SampleIndex,(int32)Ret.ReturnType,H.EntityId,H.DistanceMeters,H.Intensity,H.ActualWorldMeters.value[0],H.ActualWorldMeters.value[1],H.ActualWorldMeters.value[2],H.TargetWorldCm.X,H.TargetWorldCm.Y,H.TargetWorldCm.Z,H.TargetTriangleIndex,H.TargetMeshGeneration));
            }
            if(!Result.Returns.IsEmpty() && HitCount>0)
            {
                const auto& Selected=Result.Returns[0].Candidate;
                if(Mode==ERGLLidarReturnMode::First) Test.TestTrue(TEXT("FIRST selects actual minimum range"),FMath::Abs(Selected.DistanceMeters-MinDistance)<=1.e-6f);
                if(Mode==ERGLLidarReturnMode::Last) Test.TestTrue(TEXT("LAST selects actual maximum range"),FMath::Abs(Selected.DistanceMeters-MaxDistance)<=1.e-6f);
                if(Mode==ERGLLidarReturnMode::Strongest) Test.TestTrue(TEXT("STRONGEST selects actual maximum native intensity"),FMath::Abs(Selected.Intensity-MaxIntensity)<=1.e-6f);
            }
            if((Miss && !NativeReference) || Empty)
            {
                Test.TestTrue(TEXT("center miss remains explicit with no mesh proposal"),CenterMiss && Proposals==0 && Result.Returns.IsEmpty());
                if(Miss && Mode==ERGLLidarReturnMode::First) Test.TestTrue(TEXT("native ring detects the off-center thin fixture"),Native.Hits>0 && Native.FirstEntity==190001);
                if(Empty) Test.TestEqual(TEXT("no native hit in isolated empty fixture"),Native.Hits,0);
            }
            else if(!Miss && Mode==ERGLLidarReturnMode::First)
            {
                Test.TestTrue(TEXT("native and CPU center plane have real hit"),Native.Hits>0 && HitCount>0 && Native.FirstEntity==190001);
                // Independent double plane intersection, only for center/first on the front plane.
                const FVector Direction(1,0,0); const double Denom=FVector::DotProduct(Direction,PlaneNormal);
                const double Analytic=FVector::DotProduct(PlanePoint,PlaneNormal)/Denom;
                const auto* Center=Result.RawSamples.FindByPredicate([](const auto& H){return H.Key.SampleIndex==0;});
                if(Test.TestNotNull(TEXT("center sample"),Center) && Center->bHit) Test.TestTrue(TEXT("center distance analytic <=1mm"),FMath::Abs(double(Center->DistanceMeters)-Analytic)<=.001);
            }
            if(NativeReference)
            {
                Test.TestEqual(TEXT("native-compatible return count"),Result.Returns.Num(),Native.Hits);
                int32 SelectedIndex=0;
                for(int32 J=0;J<Native.Count;++J)if(Native.Hit[J])
                {
                    if(!Result.Returns.IsValidIndex(SelectedIndex)){Test.AddError(TEXT("missing native-compatible return"));return false;}
                    const auto& R=Result.Returns[SelectedIndex++];
                    Test.TestEqual(TEXT("native-compatible role"),R.ReturnType,Native.ReturnType[J]);
                    Test.TestEqual(TEXT("native-compatible entity"),R.Candidate.EntityId,Native.Entity[J]);
                    Test.TestTrue(TEXT("native-compatible distance <=1mm"),FMath::Abs(R.Candidate.DistanceMeters-Native.Distance[J])<=.001f);
                    Test.TestTrue(TEXT("native-compatible intensity <=.01"),FMath::Abs(R.Candidate.Intensity-Native.Intensity[J])<=.01f);
                    for(int32 Axis=0;Axis<3;++Axis)Test.TestTrue(TEXT("native-compatible XYZ component <=2mm"),FMath::Abs(R.OutputWorldMeters.value[Axis]-Native.XYZ[J].value[Axis])<=.002f);
                }
            }
            Write(*Csv,FString::Printf(TEXT("%s,%d,%d,%d,%.9g,%d,%d,%d,%d,%d,%d,%.9g,%d\n"),Names[Case],(int32)Mode,Native.Count,Native.Hits,Native.FirstDistance,Native.FirstEntity,Result.RawSamples.Num(),HitCount,OtherEntityHits,Result.Returns.Num(),Proposals,MaxResidual,CenterMiss?1:0));
        }
    }
    FRGLDivergenceSceneSnapshot Stale;Stale.LiveGeneration=RGLSceneGeneration();Stale.Generation=Stale.LiveGeneration->load()+1;
    FRGLDivergenceExecution Failed;TArray<FRGLDivergenceRay> Rays={Ray};
    Test.TestFalse(TEXT("stale scene rejected"),FRGLDivergenceRuntime::Execute(Rays,Stale,Noise,Failed));
    FRGLDivergenceSceneSnapshot Current;Current.LiveGeneration=RGLSceneGeneration();Current.Generation=Current.LiveGeneration->load();
    TArray<FRGLDivergenceRay> NoRays;FRGLDivergenceExecution EmptyResult;
    Test.TestTrue(TEXT("empty request completes with no output"),FRGLDivergenceRuntime::Execute(NoRays,Current,Noise,EmptyResult) && EmptyResult.RawSamples.IsEmpty() && EmptyResult.Returns.IsEmpty());
    Write(*Csv,TEXT("stale_scene,-1,0,0,0,-1,0,0,0,0,0,0,0\n"));
    Test.TestFalse(TEXT("CSV write succeeded"),Csv->IsError());
    Test.TestFalse(TEXT("sample CSV write succeeded"),Detail->IsError());
    return !Test.HasAnyErrors();
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRGLMeshGuidedActualQueryRetest,
    "RGL.Divergence.MeshGuided.Retest.ActualQuery",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FRGLMeshGuidedActualQueryRetest::RunTest(const FString&){return RunDivergenceGeometry(*this,false);}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRGLMeshFrustumActualQueryRetest,
    "RGL.Divergence.MeshGuided.Papers.FrustumActualQuery",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FRGLMeshFrustumActualQueryRetest::RunTest(const FString&){return RunDivergenceGeometry(*this,false,EMeshGuidedPath::FrustumMask);}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRGLMeshConeActualQueryRetest,
    "RGL.Divergence.MeshGuided.Papers.ConeActualQuery",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FRGLMeshConeActualQueryRetest::RunTest(const FString&){return RunDivergenceGeometry(*this,false,EMeshGuidedPath::EllipticalCone);}

namespace RGLMeshActualRetest
{
struct FQualityHit
{
    bool bHit = false;
    int32 Entity = INDEX_NONE;
    double Distance = 0;
    double X = 0;
};

bool TraceDenseBeam(FAutomationTestBase& Test, const FRGLDivergenceRay& Ray, FQualityHit& First, FQualityHit& Last, int32& RayCount)
{
    constexpr int32 HalfSteps = 100;
    const double H = FMath::Tan(FMath::DegreesToRadians(Ray.Settings.HorizontalDegrees * .5));
    const double V = FMath::Tan(FMath::DegreesToRadians(Ray.Settings.VerticalDegrees * .5));
    TArray<rgl_mat3x4f> Poses;
    for (int32 Y = -HalfSteps; Y <= HalfSteps; ++Y)
    {
        for (int32 Z = -HalfSteps; Z <= HalfSteps; ++Z)
        {
            if (Y*Y + Z*Z > HalfSteps*HalfSteps) continue;
            const FVector Direction = FVector(1, H*Y/HalfSteps, V*Z/HalfSteps).GetSafeNormal();
            const FVector Across = FVector::CrossProduct(Direction, FVector::UpVector).GetSafeNormal();
            const FVector Up = FVector::CrossProduct(Across, Direction);
            const auto Native = [](const FVector& P) { return FVector3f(P.X,-P.Y,P.Z); };
            const FVector3f A = Native(Across), B = Native(Up), C = Native(Direction);
            Poses.Add({{{A.X,B.X,C.X,0},{A.Y,B.Y,C.Y,0},{A.Z,B.Z,C.Z,0}}});
        }
    }
    RayCount = Poses.Num();
    TArray<rgl_vec2f> Limits;
    Limits.Init(Ray.Range, RayCount);
    FGraph G;
    const rgl_field_t Fields[] = {RGL_FIELD_DISTANCE_F32, RGL_FIELD_IS_HIT_I32, RGL_FIELD_ENTITY_ID_I32, RGL_FIELD_XYZ_VEC3_F32};
    if (!Check(Test,rgl_node_rays_from_mat3x4f(&G.Rays,Poses.GetData(),RayCount),TEXT("dense rays")) ||
        !Check(Test,rgl_node_rays_set_range(&G.Ranges,Limits.GetData(),RayCount),TEXT("dense range")) ||
        !Check(Test,rgl_node_raytrace(&G.Trace,nullptr),TEXT("dense trace")) ||
        !Check(Test,rgl_node_points_yield(&G.Yield,Fields,UE_ARRAY_COUNT(Fields)),TEXT("dense yield")) ||
        !Check(Test,rgl_graph_node_add_child(G.Rays,G.Ranges),TEXT("dense link range")) ||
        !Check(Test,rgl_graph_node_add_child(G.Ranges,G.Trace),TEXT("dense link trace")) ||
        !Check(Test,rgl_graph_node_add_child(G.Trace,G.Yield),TEXT("dense link yield")) ||
        !Check(Test,rgl_graph_run(G.Rays),TEXT("dense run"))) return false;
    int32 Count = 0, Bytes = 0;
    if (!Check(Test,rgl_graph_get_result_size(G.Yield,Fields[0],&Count,&Bytes),TEXT("dense size")) ||
        !Test.TestEqual(TEXT("dense sample count"),Count,RayCount)) return false;
    TArray<float> Distances;
    TArray<int32> Hits, Entities;
    TArray<rgl_vec3f> Positions;
    Distances.SetNumUninitialized(Count);
    Hits.SetNumUninitialized(Count);
    Entities.SetNumUninitialized(Count);
    Positions.SetNumUninitialized(Count);
    if (!Check(Test,rgl_graph_get_result_data(G.Yield,Fields[0],Distances.GetData()),TEXT("dense distance")) ||
        !Check(Test,rgl_graph_get_result_data(G.Yield,Fields[1],Hits.GetData()),TEXT("dense hit")) ||
        !Check(Test,rgl_graph_get_result_data(G.Yield,Fields[2],Entities.GetData()),TEXT("dense entity")) ||
        !Check(Test,rgl_graph_get_result_data(G.Yield,Fields[3],Positions.GetData()),TEXT("dense position"))) return false;
    for (int32 I = 0; I < Count; ++I)
    {
        if (!Hits[I]) continue;
        const FQualityHit Hit{true, Entities[I], Distances[I], Positions[I].value[0]};
        if (!First.bHit || Hit.Distance < First.Distance) First = Hit;
        if (!Last.bHit || Hit.Distance > Last.Distance) Last = Hit;
    }
    return Test.TestTrue(TEXT("dense reference contains visible surfaces"), First.bHit && Last.bHit);
}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRGLMeshReturnQualityCross,
    "GP.Experiments.DivergenceReturnQualityCross", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FRGLMeshReturnQualityCross::RunTest(const FString&)
{
    using namespace RGLMeshActualRetest;
    FString Directory;
    FParse::Value(FCommandLine::Get(), TEXT("RGLDvgRetestRaw="), Directory);
    if (!TestTrue(TEXT("quality output directory exists"), !Directory.IsEmpty() && IFileManager::Get().DirectoryExists(*Directory))) return false;
    if (!TestEqual(TEXT("all cone passes enabled"), RGLDivergenceOptimization::GetConeMask(), 7)) return false;
    TUniquePtr<FArchive> Csv(IFileManager::Get().CreateFileWriter(*(Directory/TEXT("quality.csv")), FILEWRITE_NoReplaceExisting));
    if (!TestTrue(TEXT("new quality CSV"), Csv.IsValid()) ||
        !TestTrue(TEXT("native library"), FRGLUnrealModule::Get().EnsureNativeLibraryLoaded())) return false;
    Write(*Csv, TEXT("fixture,h_deg,v_deg,budget,return,route,hit,entity,range_m,x_m,submitted,hit_samples\n"));
    FScopeLock Lock(&RGLNativeMutex());
    constexpr int32 Front = 190051, Rear = 190052;
    const auto Emit = [&](const TCHAR* Case, double H, double V, int32 Budget, const TCHAR* Mode, const TCHAR* Route,
                          const FQualityHit& Hit, int32 Submitted, int32 HitSamples)
    {
        Write(*Csv, FString::Printf(TEXT("%s,%.3f,%.3f,%d,%s,%s,%d,%d,%.9g,%.9g,%d,%d\n"),
            Case,H,V,Budget,Mode,Route,Hit.bHit?1:0,Hit.Entity,Hit.Distance,Hit.X,Submitted,HitSamples));
    };
    for (int32 Case = 0; Case < 3; ++Case)
    {
        const TCHAR* Names[] = {TEXT("asymmetric_slanted"), TEXT("partial_same_entity"), TEXT("partial_separate_entities")};
        FRGLDivergenceSceneSnapshot Scene;
        Scene.LiveGeneration = RGLSceneGeneration();
        Scene.Generation = Scene.LiveGeneration->load();
        FFixture Fixture;
        const bool bPartial = Case != 0;
        const FTransform FrontTransform(FRotator(0,bPartial ? 0 : 55,0), FVector(1000,0,0));
        if (!Fixture.Add(*this,Scene,Front,bPartial ? 1 : 4,bPartial ? -.8 : -20,bPartial ? .8 : 20,-20,20,FrontTransform,false,Case == 1)) return false;
        if (Case == 2 && !Fixture.Add(*this,Scene,Rear,1,-20,20,-20,20,FTransform(FQuat::Identity,FVector(1200,0,0)),false)) return false;
        for (const bool bHorizontalWide : {true, false})
        {
            FRGLDivergenceRay Ray;
            Ray.Pose = {{{0,0,1,0},{1,0,0,0},{0,1,0,0}}};
            Ray.Range = {{.01f,100.f}};
            Ray.Capture.StableSensorId = FGuid(1,2,3,4);
            Ray.Capture.SensorId = 41;
            Ray.Capture.Sequence = 7;
            Ray.LocalRayIndex = 0;
            Ray.Settings.Method = ERGLDivergenceMethod::MeshGuided;
            const double H = Ray.Settings.HorizontalDegrees = bHorizontalWide ? .6 : .2;
            const double V = Ray.Settings.VerticalDegrees = bHorizontalWide ? .2 : .6;
            FQualityHit DenseFirst, DenseLast;
            int32 DenseRays = 0;
            if (!TraceDenseBeam(*this,Ray,DenseFirst,DenseLast,DenseRays)) return false;
            if (bPartial && !TestTrue(TEXT("both depth layers are visible in the sampled beam"),
                    FMath::Abs(DenseFirst.X-10.0)<.001 && FMath::Abs(DenseLast.X-12.0)<.001)) return false;
            for (const auto Return : {ERGLLidarReturnMode::First, ERGLLidarReturnMode::Last})
            {
                Ray.Settings.ReturnMode = Return;
                const bool bFirst = Return == ERGLLidarReturnMode::First;
                const TCHAR* Mode = bFirst ? TEXT("FIRST") : TEXT("LAST");
                FNativeResult Native;
                if (!DirectNative(*this,Ray,Return,Native)) return false;
                FQualityHit NativeHit;
                if (Native.Hits) NativeHit = {true,Native.FirstEntity,Native.FirstDistance,Native.XYZ[0].value[0]};
                for (int32 Budget : {1, 8, 57})
                {
                    Ray.Settings.MaxSupplementalSamples = Budget;
                    Emit(Names[Case],H,V,Budget,Mode,TEXT("dense"),bFirst ? DenseFirst : DenseLast,DenseRays,INDEX_NONE);
                    Emit(Names[Case],H,V,Budget,Mode,TEXT("native"),NativeHit,INDEX_NONE,INDEX_NONE);
                    for (const EMeshGuidedPath Path : {EMeshGuidedPath::FrustumMask, EMeshGuidedPath::EllipticalCone})
                    {
                        Ray.Settings.MeshPath = Path;
                        FRGLDivergenceExecution Result;
                        if (!FRGLDivergenceRuntime::Execute({Ray},Scene,{},Result))
                        {
                            AddError(FString::Printf(TEXT("quality query failed: %s"), *Result.Error));
                            return false;
                        }
                        TestTrue(TEXT("same configured supplemental limit"), Result.EmittedRays >= 1 && Result.EmittedRays <= 1+Budget);
                        int32 Hits = 0;
                        float Extreme = bFirst ? TNumericLimits<float>::Max() : 0.f;
                        for (const auto& Sample : Result.RawSamples)
                        {
                            if (!Sample.bHit) continue;
                            ++Hits;
                            Extreme = bFirst ? FMath::Min(Extreme,Sample.DistanceMeters) : FMath::Max(Extreme,Sample.DistanceMeters);
                        }
                        TestEqual(TEXT("one selected actual hit when present"), Result.Returns.Num(), Hits > 0 ? 1 : 0);
                        FQualityHit Hit;
                        if (!Result.Returns.IsEmpty())
                        {
                            const auto& Selected = Result.Returns[0].Candidate;
                            TestTrue(TEXT("FIRST/LAST is the requested actual sample extreme"),
                                Selected.bHit && FMath::Abs(Selected.DistanceMeters-Extreme)<=1.e-6f);
                            Hit = {Selected.bHit,Selected.EntityId,Selected.DistanceMeters,Selected.ActualWorldMeters.value[0]};
                        }
                        Emit(Names[Case],H,V,Budget,Mode,Path == EMeshGuidedPath::FrustumMask ? TEXT("frustum") : TEXT("cone"),
                            Hit,Result.EmittedRays,Hits);
                    }
                }
            }
        }
    }
    TestFalse(TEXT("quality CSV write succeeded"), Csv->IsError());
    return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRGLMeshParallelOrder,
    "RGL.Divergence.MeshGuided.Optimization.ParallelOrder", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FRGLMeshParallelOrder::RunTest(const FString&)
{
    using namespace RGLMeshActualRetest;
    if (!TestTrue(TEXT("native library"), FRGLUnrealModule::Get().EnsureNativeLibraryLoaded())) return false;
    FScopeLock Lock(&RGLNativeMutex());
    FFixture Fixture;
    FRGLDivergenceSceneSnapshot Scene;
    Scene.LiveGeneration = RGLSceneGeneration();
    Scene.Generation = Scene.LiveGeneration->load();
    if (!Fixture.Add(*this, Scene, 190001, 8, -10, 10, -10, 10,
        FTransform(FQuat::Identity, FVector(1000, 0, 0)), false)) return false;

    TArray<FRGLDivergenceRay> Rays;
    for (int32 Index = 0; Index < 256; ++Index)
    {
        auto& Ray = Rays.AddDefaulted_GetRef();
        const uint32 Sensor = Index / 128;
        Ray.Capture.StableSensorId = FGuid(1, 2, 3, 4 + Sensor);
        Ray.Capture.SensorId = 41 + Sensor;
        Ray.Capture.Sequence = 7;
        Ray.LocalRayIndex = Index % 128;
        const float OriginY = Index % 7 == 0 ? 0.25f : (Index % 13 - 6) * 0.005f;
        Ray.Pose = {{{0, 0, 1, 0}, {1, 0, 0, OriginY}, {0, 1, 0, 0}}};
        Ray.Range = {{0.01f, 100.f}};
        Ray.Settings.Method = ERGLDivergenceMethod::MeshGuided;
        Ray.Settings.MeshPath = EMeshGuidedPath::FrustumMask;
        Ray.Settings.HorizontalDegrees = Ray.Settings.VerticalDegrees = 0.15;
        Ray.Settings.bEnabled = Index % 9 != 0;
        Ray.Settings.MaxSupplementalSamples = 4;
    }

    FRGLDivergenceExecution Out;
    if (!TestTrue(TEXT("actual mesh batch completes"), FRGLDivergenceRuntime::Execute(Rays, Scene, {}, Out)))
    {
        AddError(Out.Error);
        return false;
    }
    TestEqual(TEXT("center plus one supplemental native query"), Out.QueryCount, 2);
    TestTrue(TEXT("sample batch includes real supplemental rays"), Out.RawSamples.Num() > Rays.Num());
    TestEqual(TEXT("center misses leave no selected return"), Out.Returns.Num(), 219);

    FString Directory;
    FParse::Value(FCommandLine::Get(), TEXT("RGLDvgRetestRaw="), Directory);
    if (!TestTrue(TEXT("unique retest directory"), !Directory.IsEmpty() && IFileManager::Get().DirectoryExists(*Directory))) return false;
    TUniquePtr<FArchive> Csv(IFileManager::Get().CreateFileWriter(*(Directory / TEXT("mesh-parallel-order.csv")), FILEWRITE_NoReplaceExisting));
    if (!TestTrue(TEXT("new order CSV"), Csv.IsValid())) return false;
    Write(*Csv, TEXT("row,ray,sensor,local,sample,round,slot,triangle,hit,entity,range,intensity,x,y,z,target_x,target_y,target_z\n"));
    const auto Dump = [&Csv](const TCHAR* Row, const FRGLDivergenceHit& H, int32 Slot)
    {
        Write(*Csv, FString::Printf(TEXT("%s,%d,%d,%d,%d,%d,%d,%d,%d,%d,%.9g,%.9g,%.9g,%.9g,%.9g,%.17g,%.17g,%.17g\n"),
            Row, H.Key.OriginalGlobalIndex, H.Key.SensorId, H.Key.LocalRayIndex, H.Key.SampleIndex, H.Key.Round, Slot,
            H.TargetTriangleIndex, H.bHit, H.EntityId, H.DistanceMeters, H.Intensity,
            H.ActualWorldMeters.value[0], H.ActualWorldMeters.value[1], H.ActualWorldMeters.value[2],
            H.TargetWorldCm.X, H.TargetWorldCm.Y, H.TargetWorldCm.Z));
    };
    for (const auto& H : Out.RawSamples) Dump(TEXT("sample"), H, INDEX_NONE);
    for (const auto& R : Out.Returns) Dump(TEXT("return"), R.Candidate, R.ReturnOccurrence);
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRGLNativeReferenceGeometryRetest,
    "RGL.Divergence.NativeReference.Retest.Geometry",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FRGLNativeReferenceGeometryRetest::RunTest(const FString&){return RunDivergenceGeometry(*this,true);}
#endif
